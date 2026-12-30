#include "../qcommon/qcommon.h"
#include "../game/savememory.h"
#include "../game/savedevice.h"
#include "../universal/memfile.h"
#include "../universal/com_files.h"
#include "script_public.h"

extern ALIGNED(128) scrVarGlob_t scrVarGlob;
extern scrParserGlob_t scrParserGlob;

void AddSaveObjectInternal( unsigned int parentId );
void AddSaveEntry( unsigned int type, VariableUnion u );
void DoSaveEntryInternal( unsigned int type, VariableUnion u, SaveGame *save );
void Scr_DoLoadEntryInternal( VariableValue *value, MemoryFile *memFile );

/*
==============
WriteByte
==============
*/
void WriteByte( unsigned char b, SaveGame *save )
{
	SaveMemory_SaveWrite( &b, 1, save );
}

/*
==============
WriteShort
==============
*/
void WriteShort( unsigned short i, SaveGame *save )
{
	SaveMemory_SaveWrite( &i, 2, save );
}

/*
==============
WriteString
==============
*/
void WriteString( unsigned short str, SaveGame *save )
{
	const char *s;

	s = SL_ConvertToString( str );
	SaveMemory_SaveWrite( s, strlen( s ) + 1, save );
}

/*
==============
SafeWriteString
==============
*/
void SafeWriteString( unsigned short str, SaveGame *save )
{
	if ( !str )
	{
		WriteByte( 0, save );
		return;
	}

	WriteByte( 1, save );
	WriteString( str, save );
}

/*
==============
Scr_ReadString
==============
*/
unsigned short Scr_ReadString( MemoryFile *memFile )
{
	const char *string;

	string = MemFile_ReadCString( memFile );
	return SL_GetStringOfLen( string, 0, strlen( string ) + 1, 14 );
}

/*
==============
Scr_ReadOptionalString
==============
*/
unsigned short Scr_ReadOptionalString( MemoryFile *memFile )
{
	if ( !MemFile_ReadByte( memFile ) )
	{
		return 0;
	}

	return Scr_ReadString( memFile );
}

/*
==============
WriteInt
==============
*/
void WriteInt( int i, SaveGame *save )
{
	SaveMemory_SaveWrite( &i, 4, save );
}

/*
==============
WriteFloat
==============
*/
void WriteFloat( float f, SaveGame *save )
{
	SaveMemory_SaveWrite( &f, 4, save );
}

/*
==============
WriteVector
==============
*/
void WriteVector( const float *v, SaveGame *save )
{
	WriteFloat( v[0], save );
	WriteFloat( v[1], save );
	WriteFloat( v[2], save );
}

/*
==============
Scr_ReadVec3
==============
*/
const float *Scr_ReadVec3( MemoryFile *memFile )
{
	float v[3];

	v[0] = MemFile_ReadFloat( memFile );
	v[1] = MemFile_ReadFloat( memFile );
	v[2] = MemFile_ReadFloat( memFile );

	return Scr_AllocVector( v );
}

/*
==============
WriteCodepos
==============
*/
void WriteCodepos( const char *pos, SaveGame *save )
{
	WriteInt( pos ? pos - scrVarPub.programBuffer : -1, save );
}

/*
==============
Scr_ReadCodepos
==============
*/
const char *Scr_ReadCodepos( MemoryFile *memFile )
{
	int offset;

	offset = MemFile_ReadInt( memFile );

	if ( offset >= 0 )
	{
		return &scrVarPub.programBuffer[offset];
	}

	return NULL;
}

/*
==============
WriteId
==============
*/
void WriteId( unsigned int id, SaveGame *save )
{
	WriteShort( scrVarPub.saveIdMap[id], save );
}

/*
==============
Scr_ReadId
==============
*/
unsigned int Scr_ReadId( MemoryFile *memFile )
{
	unsigned int id;

	id = scrVarPub.saveIdMapRev[MemFile_ReadShort( memFile )];

	if ( id )
	{
		AddRefToObject( id );
	}

	return id;
}

/*
==============
WriteStack
==============
*/
void WriteStack( const VariableStackBuffer *stackBuf, SaveGame *save )
{
	const char *buf;
	unsigned int type;
	VariableUnion u;
	unsigned short size;

	size = stackBuf->size;
	WriteShort( size, save );
	WriteCodepos( stackBuf->pos, save );
	WriteId( stackBuf->localId, save );
	WriteByte( stackBuf->time, save );

	buf = stackBuf->buf;

	while ( size )
	{
		type = *(const unsigned char *)buf;
		buf += sizeof( unsigned char );

		u = *(const VariableUnion *)buf;
		buf += sizeof( VariableUnion );

		DoSaveEntryInternal( type, u, save );
		size--;
	}
}

/*
==============
Scr_ReadStack
==============
*/
VariableStackBuffer *Scr_ReadStack( MemoryFile *memFile )
{
	char *buf;
	unsigned short size;
	VariableStackBuffer *stackBuf;
	VariableValue value;
	int bufLen;

	size = MemFile_ReadShort( memFile );
	bufLen = STACKBUF_BUFFER_SIZE * size + sizeof( *stackBuf ) - 1;

	stackBuf = (VariableStackBuffer *)MT_Alloc( bufLen, 1 );
	stackBuf->size = size;
	stackBuf->bufLen = bufLen;
	stackBuf->pos = Scr_ReadCodepos( memFile );
	stackBuf->localId = Scr_ReadId( memFile );
	stackBuf->time = MemFile_ReadByte( memFile );

	buf = stackBuf->buf;

	while ( size )
	{
		Scr_DoLoadEntryInternal( &value, memFile );

		*buf = value.type;
		buf += sizeof( unsigned char );

		*(VariableUnion *)buf = value.u;
		buf += sizeof( VariableUnion );

		size--;
	}

	return stackBuf;
}

/*
==============
AddSaveStack
==============
*/
void AddSaveStack( const VariableStackBuffer *stackBuf )
{
	const char *buf;
	unsigned char type;
	VariableUnion u;
	unsigned short size;

	AddSaveObjectInternal( stackBuf->localId );

	size = stackBuf->size;
	buf = stackBuf->buf;

	while ( size )
	{
		type = *(const unsigned char *)buf;
		buf += sizeof( unsigned char );

		u = *(const VariableUnion *)buf;
		buf += sizeof( VariableUnion );

		AddSaveEntry( type, u );
		size--;
	}
}

/*
==============
AddSaveEntry
==============
*/
void AddSaveEntry( unsigned int type, VariableUnion u )
{
	switch ( type )
	{
	case VAR_POINTER:
		AddSaveObjectInternal( u.pointerValue );
		break;

	case VAR_STACK:
		AddSaveStack( u.stackValue );
		break;
	}
}

/*
==============
AddSaveVariable

Original name unknown.
==============
*/
void AddSaveVariable( const VariableValueInternal *entryValue )
{
	AddSaveEntry( entryValue->w.type & VAR_MASK, entryValue->u.u );
}

/*
==============
DoSaveEntry
==============
*/
void DoSaveEntry( const VariableValue *value, unsigned int name, bool isArray, SaveGame *save )
{
	VariableValue indexValue;

	DoSaveEntryInternal( value->type, value->u, save );

	if ( !isArray )
	{
		WriteByte( 0, save );
		WriteInt( name, save );
		return;
	}

	indexValue = Scr_GetArrayIndexValue( name );

	switch ( indexValue.type )
	{
	case VAR_INTEGER:
		WriteByte( 1, save );
		WriteInt( indexValue.u.intValue, save );
		break;

	case VAR_STRING:
		WriteByte( 2, save );
		WriteString( indexValue.u.stringValue, save );
		break;

	case VAR_POINTER:
		WriteByte( 3, save );
		WriteId( indexValue.u.pointerValue, save );
		break;
	}
}

/*
==============
Scr_DoLoadEntryInternal
==============
*/
void Scr_DoLoadEntryInternal( VariableValue *value, MemoryFile *memFile )
{
	value->type = MemFile_ReadByte( memFile );

	switch ( value->type & VAR_MASK )
	{
	case VAR_STRING:
	case VAR_ISTRING:
		value->u.stringValue = Scr_ReadString( memFile );
		break;

	case VAR_VECTOR:
		value->u.vectorValue = Scr_ReadVec3( memFile );
		break;

	case VAR_FLOAT:
		value->u.floatValue = MemFile_ReadFloat( memFile );
		break;

	case VAR_INTEGER:
	case VAR_ANIMATION:
		value->u.intValue = MemFile_ReadInt( memFile );
		break;

	case VAR_CODEPOS:
	case VAR_FUNCTION:
		value->u.codePosValue = Scr_ReadCodepos( memFile );
		break;

	case VAR_POINTER:
		value->u.pointerValue = Scr_ReadId( memFile );
		break;

	case VAR_STACK:
		value->u.stackValue = Scr_ReadStack( memFile );
		break;
	}
}

/*
==============
Scr_DoLoadEntry
==============
*/
unsigned int Scr_DoLoadEntry( VariableValue *value, MemoryFile *memFile )
{
	Scr_DoLoadEntryInternal( value, memFile );

	switch ( MemFile_ReadByte( memFile ) )
	{
	case 0:
		return MemFile_ReadInt( memFile );

	case 1:
		return MemFile_ReadInt( memFile ) + MAX_ARRAYINDEX;

	case 2:
		return Scr_ReadString( memFile );

	case 3:
		return Scr_ReadId( memFile ) + SL_MAX_STRING_INDEX;

	default:
		return 0;
	}
}

/*
==============
AddSaveObjectChildren
==============
*/
void AddSaveObjectChildren( unsigned int parentId )
{
	VariableValueInternal *parentValue;
	VariableValueInternal *entryValue;
	VariableValue indexValue;
	unsigned int id;
	bool isArray;
	unsigned int type;

	parentValue = &scrVarGlob.variableList[parentId];
	type = parentValue->w.type & VAR_MASK;
	isArray = type == VAR_ARRAY;

	for ( id = FindNextSibling( parentId ); id; id = FindNextSibling( id ) )
	{
		entryValue = &scrVarGlob.variableList[id];

		if ( isArray )
		{
			indexValue = Scr_GetArrayIndexValue( entryValue->w.name >> VAR_NAME_BITS );

			if ( indexValue.type == VAR_POINTER )
			{
				AddSaveObjectInternal( indexValue.u.pointerValue );
			}
		}

		AddSaveVariable( entryValue );
	}

	switch ( type )
	{
	case VAR_CHILD_THREAD:
		AddSaveObjectInternal( (unsigned short)( parentValue->w.parentLocalId >> VAR_NAME_BITS ) );
	case VAR_THREAD:
	case VAR_NOTIFY_THREAD:
	case VAR_TIME_THREAD:
		AddSaveObjectInternal( parentValue->u.o.u.self );
		break;

	case VAR_DEAD_ENTITY:
		AddSaveObjectInternal( parentValue->u.o.u.nextEntId );
		break;
	}
}

/*
==============
AddSaveObjectInternal
==============
*/
void AddSaveObjectInternal( unsigned int parentId )
{
	if ( parentId && !scrVarPub.saveIdMap[parentId] )
	{
		scrVarPub.saveIdMap[parentId] = ++scrVarPub.savecount;
		scrVarPub.saveIdMapRev[scrVarPub.savecount] = parentId;
	}
}

/*
==============
DoSaveObjectInfo
==============
*/
void DoSaveObjectInfo( unsigned int parentId, SaveGame *save )
{
	VariableValueInternal *parentValue;
	unsigned int childCount;
	unsigned int id;
	bool isArray;
	VariableValueInternal *entryValue;
	unsigned int type;
	VariableValue value;

	parentValue = &scrVarGlob.variableList[parentId];
	type = parentValue->w.type & VAR_MASK;

	WriteByte( type, save );

	switch ( type )
	{
	case VAR_THREAD:
		WriteId( parentValue->u.o.u.self, save );
		break;

	case VAR_NOTIFY_THREAD:
		WriteId( parentValue->u.o.u.self, save );
		SafeWriteString( parentValue->w.notifyName >> VAR_NAME_BITS, save );
		break;

	case VAR_TIME_THREAD:
		WriteId( parentValue->u.o.u.self, save );
		WriteInt( parentValue->w.waitTime >> VAR_NAME_BITS, save );
		break;

	case VAR_CHILD_THREAD:
		WriteId( parentValue->u.o.u.self, save );
		WriteId( (unsigned short)( parentValue->w.parentLocalId >> VAR_NAME_BITS ), save );
		break;

	case VAR_ENTITY:
		WriteShort( parentValue->u.o.u.entnum, save );
		WriteShort( parentValue->w.classnum >> VAR_NAME_BITS, save );
		break;

	case VAR_DEAD_ENTITY:
		WriteId( parentValue->u.o.u.nextEntId, save );
		break;
	}

	isArray = type == VAR_ARRAY;
	childCount = 0;

	for ( id = FindNextSibling( parentId ); id; id = FindNextSibling( id ) )
	{
		childCount++;
	}

	WriteShort( childCount, save );

	// last child first, so that loading builds the same list again
	for ( id = FindPrevSibling( parentId ); id; id = FindPrevSibling( id ) )
	{
		entryValue = &scrVarGlob.variableList[id];

		value.type = entryValue->w.type & VAR_MASK;
		value.u = entryValue->u.u;

		DoSaveEntry( &value, entryValue->w.name >> VAR_NAME_BITS, isArray, save );
	}
}

/*
==============
Scr_ConvertThreadToSave
==============
*/
scr_thread_t Scr_ConvertThreadToSave( scr_thread_t handle )
{
	if ( !handle )
	{
		return 0;
	}

	AddSaveObjectInternal( handle );
	return scrVarPub.saveIdMap[handle];
}

/*
==============
Scr_ConvertThreadFromLoad
==============
*/
scr_thread_t Scr_ConvertThreadFromLoad( scr_thread_t handle )
{
	if ( !handle )
	{
		return 0;
	}

	handle = scrVarPub.saveIdMapRev[handle];
	AddRefToObject( handle );
	return handle;
}

/*
==============
Scr_DoLoadObjectInfo
==============
*/
void Scr_DoLoadObjectInfo( unsigned short parentId, MemoryFile *memFile )
{
	VariableValueInternal *parentValue;
	unsigned int type;
	unsigned int name;
	int i;
	bool isArray;
	VariableValue value;
	VariableValue indexValue;
	VariableValueInternal *entryValue;

	parentValue = &scrVarGlob.variableList[parentId];

	type = MemFile_ReadByte( memFile );
	parentValue->w.type = ( parentValue->w.type & ~VAR_MASK ) | type;

	switch ( type )
	{
	case VAR_THREAD:
		parentValue->u.o.u.self = Scr_ReadId( memFile );
		break;

	case VAR_NOTIFY_THREAD:
		parentValue->u.o.u.self = Scr_ReadId( memFile );
		parentValue->w.notifyName |= Scr_ReadOptionalString( memFile ) << VAR_NAME_BITS;
		break;

	case VAR_TIME_THREAD:
		parentValue->u.o.u.self = Scr_ReadId( memFile );
		parentValue->w.waitTime |= MemFile_ReadInt( memFile ) << VAR_NAME_BITS;
		break;

	case VAR_CHILD_THREAD:
		parentValue->u.o.u.self = Scr_ReadId( memFile );
		parentValue->w.parentLocalId |= Scr_ReadId( memFile ) << VAR_NAME_BITS;
		break;

	case VAR_ENTITY:
		parentValue->u.o.u.entnum = MemFile_ReadShort( memFile );
		parentValue->w.classnum |= MemFile_ReadShort( memFile ) << VAR_NAME_BITS;
		break;

	case VAR_DEAD_ENTITY:
		parentValue->u.o.u.nextEntId = Scr_ReadId( memFile );
		break;

	case VAR_ARRAY:
		parentValue->u.o.u.size = 0;
		break;
	}

	isArray = type == VAR_ARRAY;

	for ( i = (unsigned short)MemFile_ReadShort( memFile ); i > 0; i-- )
	{
		name = Scr_DoLoadEntry( &value, memFile );
		entryValue = &scrVarGlob.variableList[GetVariable( parentId, name )];

		// the new array entry took its own reference to the key
		if ( isArray )
		{
			indexValue = Scr_GetArrayIndexValue( name );
			RemoveRefToValue( &indexValue );
		}

		entryValue->w.type |= value.type;
		entryValue->u.u = value.u;
	}
}

/*
==============
Scr_SavePre
==============
*/
void Scr_SavePre( int sys )
{
	int classnum;

	Com_Memset( scrVarPub.saveIdMap, 0, sizeof( scrVarPub.saveIdMap ) );
	Com_Memset( scrVarPub.saveIdMapRev, 0, sizeof( scrVarPub.saveIdMapRev ) );
	scrVarPub.savecount = 0;

	AddSaveObjectInternal( scrVarPub.levelId );
	AddSaveObjectInternal( scrVarPub.animId );
	AddSaveObjectInternal( scrVarPub.timeArrayId );
	AddSaveObjectInternal( scrVarPub.pauseArrayId );
	AddSaveObjectInternal( scrVarPub.freeEntList );

	for ( classnum = 0; classnum < CLASS_NUM_COUNT; classnum++ )
	{
		AddSaveObjectInternal( g_classMap[classnum].entArrayId );
	}

	AddSaveVariable( &scrVarGlob.variableList[scrVarPub.gameId] );
}

/*
==============
WriteGameEntry
==============
*/
void WriteGameEntry( SaveGame *save )
{
	DoSaveEntryInternal( scrVarGlob.variableList[scrVarPub.gameId].w.type & VAR_MASK, scrVarGlob.variableList[scrVarPub.gameId].u.u, save );
}

/*
==============
Scr_ReadGameEntry
==============
*/
void Scr_ReadGameEntry( MemoryFile *memFile )
{
	VariableValue tempValue;

	scrVarPub.gameId = AllocValue();
	Scr_DoLoadEntryInternal( &tempValue, memFile );

	scrVarGlob.variableList[scrVarPub.gameId].w.type |= tempValue.type;
	scrVarGlob.variableList[scrVarPub.gameId].u.u = tempValue.u;
}

/*
==============
Scr_SavePost
==============
*/
void Scr_SavePost( SaveGame *save )
{
	unsigned int i;
	int savecount;

	// saving the children can add more objects to the list
	savecount = 0;

	while ( savecount < scrVarPub.savecount )
	{
		savecount++;
		AddSaveObjectChildren( scrVarPub.saveIdMapRev[savecount] );
	}

	WriteInt( scrVarPub.time, save );
	WriteShort( scrVarPub.savecount, save );

	for ( i = 1; i <= scrVarPub.savecount; i++ )
	{
		DoSaveObjectInfo( scrVarPub.saveIdMapRev[i], save );
	}

	WriteGameEntry( save );
	WriteId( scrVarPub.levelId, save );
	WriteId( scrVarPub.animId, save );
	WriteId( scrVarPub.timeArrayId, save );
	WriteId( scrVarPub.pauseArrayId, save );
	WriteId( scrVarPub.freeEntList, save );

	for ( i = 0; i < CLASS_NUM_COUNT; i++ )
	{
		WriteId( g_classMap[i].entArrayId, save );
	}
}

/*
==============
Scr_SaveShutdown
==============
*/
void Scr_SaveShutdown( unsigned char savegame )
{
}

/*
==============
Scr_LoadPre
==============
*/
void Scr_LoadPre( int sys, SaveGame *save )
{
	unsigned int i;
	int len;
	unsigned int id;
	MemoryFile *memFile;

	SaveMemory_LoadRead( &len, 4, save );
	memFile = SaveMemory_GetMemoryFile( save );

	scrVarPub.time = MemFile_ReadInt( memFile );
	scrVarPub.savecount = MemFile_ReadShort( memFile );

	Com_Memset( scrVarPub.saveIdMap, 0, sizeof( scrVarPub.saveIdMap ) );
	Com_Memset( scrVarPub.saveIdMapRev, 0, sizeof( scrVarPub.saveIdMapRev ) );

	for ( i = 1; i <= scrVarPub.savecount; i++ )
	{
		id = AllocObject();
		scrVarPub.saveIdMapRev[i] = id;
		scrVarPub.saveIdMap[id] = i;
	}

	for ( i = 1; i <= scrVarPub.savecount; i++ )
	{
		Scr_DoLoadObjectInfo( scrVarPub.saveIdMapRev[i], memFile );
	}

	Scr_ReadGameEntry( memFile );
	scrVarPub.levelId = Scr_ReadId( memFile );
	scrVarPub.animId = Scr_ReadId( memFile );
	scrVarPub.timeArrayId = Scr_ReadId( memFile );
	scrVarPub.pauseArrayId = Scr_ReadId( memFile );
	scrVarPub.freeEntList = Scr_ReadId( memFile );

	for ( i = 0; i < CLASS_NUM_COUNT; i++ )
	{
		RemoveRefToObject( g_classMap[i].entArrayId );
		g_classMap[i].entArrayId = Scr_ReadId( memFile );
	}
}

/*
==============
Scr_LoadShutdown
==============
*/
void Scr_LoadShutdown()
{
	unsigned int i;

	for ( i = 1; i <= scrVarPub.savecount; i++ )
	{
		RemoveRefToObject( scrVarPub.saveIdMapRev[i] );
	}
}

/*
==============
DoSaveEntryInternal
==============
*/
void DoSaveEntryInternal( unsigned int type, VariableUnion u, SaveGame *save )
{
	WriteByte( type, save );

	switch ( type )
	{
	case VAR_STRING:
	case VAR_ISTRING:
		WriteString( u.stringValue, save );
		break;

	case VAR_VECTOR:
		WriteVector( u.vectorValue, save );
		break;

	case VAR_FLOAT:
		WriteFloat( u.floatValue, save );
		break;

	case VAR_INTEGER:
		WriteInt( u.intValue, save );
		break;

	case VAR_ANIMATION:
		WriteInt( u.intValue, save );
		break;

	case VAR_CODEPOS:
	case VAR_FUNCTION:
		WriteCodepos( u.codePosValue, save );
		break;

	case VAR_POINTER:
		WriteId( u.pointerValue, save );
		break;

	case VAR_STACK:
		WriteStack( u.stackValue, save );
		break;
	}
}

/*
==============
Scr_SaveSource
==============
*/
void Scr_SaveSource( SaveGame *save )
{
	SaveMemory_SaveWrite( &scrVarPub.developer, 1, save );
	SaveMemory_SaveWrite( &scrVarPub.developer_script, 1, save );
}

/*
==============
SaveMemory_SaveWriteImmediate
==============
*/
void SaveMemory_SaveWriteImmediate( const void *buffer, int len, SaveImmediate *save )
{
	FS_Write( buffer, len, save->f );
	save->saveByteCount += len;
}

/*
==============
Scr_SaveSourceImmediate
==============
*/
void Scr_SaveSourceImmediate( SaveImmediate *save )
{
	unsigned int sourceBufferIndex;
	int count;
	SourceBufferInfo *sourceBuffer;

	if ( !scrVarPub.developer )
	{
		return;
	}

	count = 0;

	for ( sourceBufferIndex = 0; sourceBufferIndex < scrParserPub.sourceBufferLookupLen; sourceBufferIndex++ )
	{
		if ( scrParserPub.sourceBufferLookup[sourceBufferIndex].archive )
		{
			count++;
		}
	}

	SaveMemory_SaveWriteImmediate( &count, 4, save );

	for ( sourceBufferIndex = 0; sourceBufferIndex < scrParserPub.sourceBufferLookupLen; sourceBufferIndex++ )
	{
		sourceBuffer = &scrParserPub.sourceBufferLookup[sourceBufferIndex];

		if ( !sourceBuffer->archive )
		{
			continue;
		}

		SaveMemory_SaveWriteImmediate( &sourceBuffer->len, 4, save );

		if ( sourceBuffer->len > 0 )
		{
			SaveMemory_SaveWriteImmediate( sourceBuffer->sourceBuf, sourceBuffer->len, save );
		}
	}
}

/*
==============
Scr_LoadSource
==============
*/
void Scr_LoadSource( SaveGame *save, fileHandle_t fileHandle )
{
	int i;
	bool developer;
	SaveSourceBufferInfo *saveSourceBuffer;

	SaveMemory_LoadRead( &developer, 1, save );
	SaveMemory_LoadRead( &scrVarPub.developer_script, 1, save );

	if ( !developer )
	{
		return;
	}

	ReadFromDevice( &scrParserGlob.saveSourceBufferLookupLen, 4, fileHandle );
	scrParserGlob.saveSourceBufferLookup = (SaveSourceBufferInfo *)Z_Malloc( scrParserGlob.saveSourceBufferLookupLen * sizeof( SaveSourceBufferInfo ) );

	for ( i = scrParserGlob.saveSourceBufferLookupLen - 1; i >= 0; i-- )
	{
		saveSourceBuffer = &scrParserGlob.saveSourceBufferLookup[i];
		ReadFromDevice( &saveSourceBuffer->len, 4, fileHandle );

		if ( saveSourceBuffer->len > 0 )
		{
			saveSourceBuffer->sourceBuf = (char *)Z_Malloc( saveSourceBuffer->len );
			ReadFromDevice( saveSourceBuffer->sourceBuf, saveSourceBuffer->len, fileHandle );
		}
		else
		{
			saveSourceBuffer->sourceBuf = NULL;
		}
	}
}

/*
==============
Scr_SkipSource
==============
*/
void Scr_SkipSource( SaveGame *save, fileHandle_t fileHandle )
{
	bool developer;
	int saveSourceBufferLookupLen;
	int len;
	int i;

	SaveMemory_LoadRead( &developer, 1, save );
	SaveMemory_LoadRead( &scrVarPub.developer_script, 1, save );

	if ( !developer || !fileHandle )
	{
		return;
	}

	ReadFromDevice( &saveSourceBufferLookupLen, 4, fileHandle );

	for ( i = saveSourceBufferLookupLen - 1; i >= 0; i-- )
	{
		ReadFromDevice( &len, 4, fileHandle );

		if ( len > 0 )
		{
			ReadFromDevice( NULL, len, fileHandle );
		}
	}
}
