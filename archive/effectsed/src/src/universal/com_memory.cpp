#include "../qcommon/qcommon.h"
#include "dvar.h"
#include "com_files.h"
#include "com_memory.h"
#include <windows.h>

#define HUNK_MAX_ALIGNEMT 4096

void Hunk_CheckTempMemoryClear( void );
void Hunk_CheckTempMemoryHighClear( void );

static fileData_t *com_fileDataHashTable[FILEDATA_HASH_SIZE];
static fileData_t *com_hunkData;

// storage in its original order; the unreferenced blocks keep that layout
int g_largeLocalPos;	// unreferenced storage, sized from the layout
__declspec(align(4)) static char mem_unreferenced0[0x58];
static byte g_largeLocalBuf[0x100000];
static int mem_unreferenced1;

static hunkUsed_t hunk_low;
static hunkUsed_t hunk_high;
static byte *s_hunkData = NULL;
static byte *s_origHunkData = NULL;
static int s_hunkTotal;
int com_memory_unreferenced; // unreferenced; its name is not known
void Z_FreeInternal( void *ptr )
{
	free( ptr );
}

void Z_VirtualFreeInternal( void *ptr )
{
	VirtualFree( ptr, 0, MEM_RELEASE );
}

// unreferenced; its name is not known
static void Z_FreeRaw( void *ptr );

#line 43
void Z_VirtualDecommit( void *ptr, int size )
{
	VirtualFree( ptr, size, MEM_DECOMMIT );
}

#line 220
static void Z_MallocFailed( int size )
{
	assertFail( 0, "Z_Malloc: failed to allocate %d bytes", size );
	Com_Printf( "Z_Malloc: failed to allocate %d bytes\n", size );
	Com_Error( ERR_FATAL, "Z_Malloc: EXE_ERR_OUT_OF_MEMORY" );
}

static void *Z_MallocRaw( int size )
{
	return malloc( size );
}

void *Z_TryMallocInternal( int size )
{
	void *buf;

	buf = Z_MallocRaw( size );
	if ( buf )
		Com_Memset( buf, 0, size );

	return buf;
}

void *Z_MallocInternal( int size )
{
	void *buf;

	buf = Z_TryMallocInternal( size );
	if ( !buf )
		Z_MallocFailed( size );

	return buf;
}

void *Z_MallocGarbageInternal( int size )
{
	void *buf;

	buf = Z_MallocRaw( size );
	if ( !buf )
		Z_MallocFailed( size );

	return buf;
}



void *CommitMemory(int size)
{
    return VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE);
}

#line 521
void *Z_VirtualAllocInternal(unsigned int size)
{
    void *buf = CommitMemory(size);
    if (!buf)
    {
        assertFail(0, "Z_VirtualAlloc: failed to allocate %d bytes", size);
        Com_Printf("Z_VirtualAlloc: failed to allocate %d bytes\n", size);
        Com_Error(ERR_FATAL, "Z_VirtualAlloc: EXE_ERR_OUT_OF_MEMORY");
    }
    return buf;
}

// unreferenced; its name is not known
void *Z_VirtualReserve(int size);

void *Z_VirtualReserve(int size)
{
    return VirtualAlloc(0, size, MEM_RESERVE, PAGE_READWRITE);
}

#line 547
void Z_VirtualCommitInternal(void *ptr, int size)
{
    if (!VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE))
    {
        assertFail(0, "Z_VirtualCommit: failed to allocate %d bytes", size);
        Com_Printf("Z_VirtualCommit: failed to allocate %d bytes\n", size);
        Com_Error(ERR_FATAL, "Z_VirtualCommit: EXE_ERR_OUT_OF_MEMORY");
    }
}

// unreferenced; its name is not known


char *CopyStringInternal( const char *in )
{
    int len = strlen( in ) + 1;
    char *buf = (char *)Z_MallocInternal( len );
    strcpy( buf, in );
    return buf;
}



void ReplaceStringInternal( const char **str, const char *in )
{
    int len = strlen( in );
    char *newStr = (char *)*str;

    if ( !newStr || strlen( newStr ) < len )
    {
        if ( newStr )
        {
            Z_FreeInternal( newStr );
        }
        newStr = (char *)Z_MallocInternal( len + 1 );
        *str = newStr;
    }
    strcpy( newStr, in );
}

#line 593
void Com_Meminfo_f( void );

#line 609
void Com_TouchMemory( void );

#line 799
void Com_InitHunkMemory( void )
{
	assert( Sys_IsMainThread() );
	assert( !s_hunkData );

	if ( FS_LoadStack() != 0 )
		Com_Error( ERR_FATAL, "Hunk initialization failed. File system load stack not zero" );

	const dvar_t *com_hunkMegs = Dvar_RegisterInt(
		"com_hunkMegs",
		176,
		128,
		512,
		DVAR_ARCHIVE | DVAR_LATCH | DVAR_CHANGEABLE_RESET );

	s_hunkTotal = com_hunkMegs->current.integer << 20;
	s_hunkData = (byte *)VirtualAlloc( NULL, s_hunkTotal, MEM_COMMIT, PAGE_READWRITE );
	if ( !s_hunkData )
		Com_Error( ERR_FATAL, va( "EXE_ERR_HUNK_ALLOC_FAILED%i", s_hunkTotal / 0x100000 ) );

	memset( s_hunkData, 0xce, s_hunkTotal );
	s_origHunkData = s_hunkData;
	Hunk_Clear();
}

#line 877
void Hunk_Shutdown( void )
{
	assert( Sys_IsMainThread() );
	assert(s_hunkData);
	assert(s_origHunkData);
	Z_VirtualFreeInternal( s_origHunkData );
	s_hunkData = NULL;
	s_origHunkData = NULL;
	s_hunkTotal = 0;
	memset( &hunk_low, 0, sizeof( hunk_low ) );
	memset( &hunk_high, 0, sizeof( hunk_high ) );
}

static void *Hunk_FindDataForFileInternal( int type, const char *name, int hash )
{
	fileData_t *searchFileData;

	for ( searchFileData = com_fileDataHashTable[hash]; searchFileData; searchFileData = searchFileData->next )
	{
		if ( searchFileData->type != type )
			continue;

		if ( !stricmp( searchFileData->name, name ) )
			return searchFileData->data;
	}

	return NULL;
}

void *Hunk_FindDataForFile( int type, const char *name )
{
	int hash;

	hash = FS_HashFileName( name, FILEDATA_HASH_SIZE );

	return Hunk_FindDataForFileInternal( type, name, hash );
}

#line 939
qboolean Hunk_DataOnHunk( void *data )
{
	assert( Sys_IsMainThread() );
	assert(s_hunkData);
	if ( data < s_hunkData )
		return 0;

	if ( data >= &s_hunkData[s_hunkTotal] )
		return 0;

	return 1;
}

#line 959
const char *Hunk_SetDataForFile( int type, const char *name, void *data, void *(*alloc)(int) )
{
	unsigned int size;
	fileData_s *fileData;
	int hash;
	assert( Sys_IsMainThread() );
	hash = FS_HashFileName( name, FILEDATA_HASH_SIZE );

	assert( !Hunk_FindDataForFileInternal( type, name, hash ) );
	size = strlen( name ) + sizeof( fileData_t );
	fileData = (fileData_s *)alloc( size );
	fileData->data = data;
	fileData->type = type;

#line 977
	assert( type == fileData->type );
	strcpy( fileData->name, name );
	fileData->next = com_fileDataHashTable[hash];
	com_fileDataHashTable[hash] = fileData;
	return fileData->name;
}

#line 998
void Hunk_AddData( int type, void *data, void *(*alloc)(int) )
{
	fileData_t *fileData;
#line 995
	assert( Sys_IsMainThread() );
#line 1002
	fileData = (fileData_t *)alloc( sizeof( fileData_t ) - 1 );
	fileData->data = data;
	fileData->type = type;
	assert(type == fileData->type);
	fileData->next = com_hunkData;
	com_hunkData = fileData;
}

#line 1022
void Hunk_OverrideDataForFile( int type, const char *name, void *data )
{
	int hash;
	fileData_t *searchFileData;
#line 1022
	assert( Sys_IsMainThread() );
#line 1027
	hash = FS_HashFileName( name, 1024 );
	for ( searchFileData = com_fileDataHashTable[hash]; searchFileData; searchFileData = searchFileData->next )
	{
		if ( searchFileData->type == type && !stricmp( searchFileData->name, name ) )
		{
			searchFileData->data = data;
			return;
		}
	}

	assertFailMsg( 0, "Hunk_OverrideDataForFile: could not find data" );
}


static void Hunk_ClearDataFor( fileData_t **pFileData, unsigned char *low, unsigned char *high )
{
#line 1052
	assert( Sys_IsMainThread() );
	while ( *pFileData )
	{
		fileData_t *fileData = *pFileData;

		if ( (unsigned char *)fileData >= low && (unsigned char *)fileData < high )
		{
			*pFileData = fileData->next;
		}
		else
		{
			pFileData = &fileData->next;
		}
	}
}

#line 1072
void Hunk_ClearData( void )
{
	unsigned char *low;
	unsigned char *high;
	unsigned int hash;
	fileData_t **pFileData;
#line 1103
	assert( Sys_IsMainThread() );
	low = &s_hunkData[hunk_low.permanent];
	high = s_hunkData + s_hunkTotal - hunk_high.permanent;

	for ( hash = 0; hash < FILEDATA_HASH_SIZE; ++hash )
	{
		pFileData = &com_fileDataHashTable[hash];
		Hunk_ClearDataFor( pFileData, low, high );
	}

	Hunk_ClearDataFor( &com_hunkData, low, high );
}

static void DB_EnumXAssetsFor( fileData_t *fileData, int fileDataType, void (*func)(XAssetHeader, void *), void *inData )
{
	void *data;
	XAssetHeader header;

	header.data = NULL;

	for ( ; fileData; fileData = fileData->next )
	{
		if ( fileData->type != fileDataType )
			continue;

		data = fileData->data;

		switch ( fileData->type )
		{
		case FILEDATA_XMODEL:
			header.model = (XModel *)data;
			func( header, inData );
			break;
		}
	}
}

void DB_EnumXAssets( XAssetType type, void (*func)(XAssetHeader, void *), void *inData, bool includeOverride )
{
	unsigned int i;
	fileData_t *fileData;
	int fileDataType;
#line 1111
	switch ( type )
	{
	case ASSET_TYPE_XMODEL:
		fileDataType = FILEDATA_XMODEL;
		for ( i = 0; i < FILEDATA_HASH_SIZE; ++i )
		{
			fileData = com_fileDataHashTable[i];
			DB_EnumXAssetsFor( fileData, fileDataType, func, inData );
		}
		break;
	}
}


int Hunk_SetMark( void )
{
#line 1211
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryHighClear();
	return hunk_high.permanent;
}

void Hunk_ClearHigh( int memory )
{
#line 1226
	assert( Sys_IsMainThread() );
#line 1134
	Hunk_CheckTempMemoryHighClear();
	hunk_high.temp = memory;
	hunk_high.permanent = memory;
	Hunk_ClearData();
}

int Hunk_GetLowPermanent( void )
{
#line 1246
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryClear();
	return hunk_low.permanent;
}

void Hunk_ClearLow( int memory )
{
#line 1261
	assert( Sys_IsMainThread() );
#line 1150
	Hunk_CheckTempMemoryClear();
	hunk_low.temp = memory;
	hunk_low.permanent = memory;
	Hunk_ClearData();
}
void Hunk_Clear( void )
{
#line 1282
	assert( Sys_IsMainThread() );
#line 1158
	hunk_low.permanent = 0;
	hunk_low.temp = 0;
	hunk_high.permanent = 0;
	hunk_high.temp = 0;
	Hunk_ClearData();
}
int Hunk_Used( void )
{
#line 1308
	assert( Sys_IsMainThread() || Sys_IsRenderThread() );
	return hunk_low.permanent + hunk_high.permanent;
}

void *Hunk_AllocInternal( int size )
{
#line 1333
	assert( Sys_IsMainThread() );
#line 1173
	return Hunk_AllocAlignInternal( size, 32 );
}

#line 1363
void *Hunk_AllocAlignInternal( int size, int alignment )
{
	void *buf;
	assert( Sys_IsMainThread() );
	assert(s_hunkData);

#line 1374
	assert(!(alignment & (alignment - 1)));
	assert(alignment <= HUNK_MAX_ALIGNEMT);
	Hunk_CheckTempMemoryHighClear();
	--alignment;
	hunk_high.permanent += size;
	hunk_high.permanent = ( hunk_high.permanent + alignment ) & ~alignment;
	buf = s_hunkData + s_hunkTotal - hunk_high.permanent;
	hunk_high.temp = hunk_high.permanent;

	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    "Hunk_AllocAlign failed on %i bytes (total %i MB, low %i MB, high %i MB)",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ) );
	}

#line 1403
	assert(!(((int)buf) & alignment));
	memset( buf, 0, size );

	return buf;
}

#line 1422
void *Hunk_AllocateTempMemoryHighInternal( int size )
{
	void *buf;
	assert( Sys_IsMainThread() );
	assert(s_hunkData);
	hunk_high.temp += size;
	hunk_high.temp = PAD( hunk_high.temp, 16 );

	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    "Hunk_AllocateTempMemoryHigh: failed on %i bytes (total %i MB, low %i MB, high %i MB)",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ) );
	}

	buf = s_hunkData + s_hunkTotal - hunk_high.temp;



	assert(!(((int)buf) & 15));
	return buf;
}

void Hunk_ClearTempMemoryHighInternal( void )
{
#line 1463
	assert( Sys_IsMainThread() );
#line 1452
	hunk_high.temp = hunk_high.permanent;
}

void *Hunk_AllocLowInternal( int size )
{
#line 1492
	assert( Sys_IsMainThread() );
#line 1458
	return Hunk_AllocLowAlignInternal( size, 32 );
}

#line 1522
void *Hunk_AllocLowAlignInternal( int size, int alignment )
{
	void *buf;
	assert( Sys_IsMainThread() );
	assert(s_hunkData);

#line 1533
	assert(!(alignment & (alignment - 1)));
	assert(alignment <= HUNK_MAX_ALIGNEMT);
	Hunk_CheckTempMemoryClear();
	--alignment;
	hunk_low.permanent = ( hunk_low.permanent + alignment ) & ~alignment;
	buf = &s_hunkData[hunk_low.permanent];
	hunk_low.permanent += size;
	hunk_low.temp = hunk_low.permanent;

	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    "Hunk_AllocLowAlign failed on %i bytes (total %i MB, low %i MB, high %i MB)",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ) );
	}

#line 1562
	assert(!(((int)buf) & alignment));
	memset( buf, 0, size );

	return buf;
}

#line 1576
void Hunk_ConvertTempToPermLowInternal( void )
{
	assert( Sys_IsMainThread() );
	assert( s_hunkData );

	assert( hunk_low.temp >= hunk_low.permanent );
	hunk_low.permanent = hunk_low.temp;
}

#line 1602
void *Hunk_AllocateTempMemoryInternal( int size );
void *Hunk_AllocateTempMemoryInternal( int size )
{
	void *buf;
	hunkHeader_t *hdr;
	int prev_temp;
	assert( Sys_IsMainThread() );
	if ( !s_hunkData )
		return Z_MallocInternal( size );
	size += sizeof( hunkHeader_t );
	prev_temp = hunk_low.temp;
	hunk_low.temp = PAD( hunk_low.temp, 16 );
	buf = &s_hunkData[hunk_low.temp];
	hunk_low.temp += size;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    "Hunk_AllocateTempMemory: failed on %i bytes (total %i MB, low %i MB, high %i MB), needs %i more hunk bytes",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ),
		    hunk_low.temp + hunk_high.temp - s_hunkTotal );
	}
	hdr = (hunkHeader_t *)buf;
	buf = hdr + 1;

#line 1639
	assert( !(((int)buf) & 15) );
	hdr->magic = HUNK_MAGIC;
	hdr->size = hunk_low.temp - prev_temp;
	return buf;
}

#line 1653
void *Hunk_ReallocateTempMemoryInternal( int size )
{
	void *buf;
#line 1666
	assert( Sys_IsMainThread() );
	assert( s_hunkData );
#line 1658
	hunk_low.temp = PAD( hunk_low.permanent, 32 );
	buf = &s_hunkData[hunk_low.temp];
	hunk_low.temp += size;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    "Hunk_ReallocateTempMemory: failed on %i bytes (total %i MB, low %i MB, high %i MB)",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ) );
	}
	return buf;
}

#line 1696
void Hunk_FreeTempMemory( void *buf )
{
	hunkHeader_t *hdr;
	assert( Sys_IsMainThread() );
	if ( !s_hunkData )
	{
		free( buf );
		return;
	}

	hdr = (hunkHeader_t *)buf - 1;
	if ( hdr->magic != 0x89537892 )
		Com_Error( ERR_FATAL, "Hunk_FreeTempMemory: bad magic" );

	hdr->magic = 0x89537893;

#line 1717
	assert( hdr == (void *)( s_hunkData + ((hunk_low.temp - hdr->size + 15) & ~15) ) );
	hunk_low.temp -= hdr->size;
}

#line 1734
void Hunk_ClearTempMemoryInternal( void )
{
#line 1735
	assert( Sys_IsMainThread() );
#line 1737
	if ( s_hunkData )
		hunk_low.temp = hunk_low.permanent;
}

#line 1753
void Hunk_CheckTempMemoryClear( void )
{
	assert( Sys_IsMainThread() );
	assert( s_hunkData );
	assert( hunk_low.temp == hunk_low.permanent );
}

#line 1766
void Hunk_CheckTempMemoryHighClear( void )
{
	assert( Sys_IsMainThread() );
	assert( s_hunkData );
	assert( hunk_high.temp == hunk_high.permanent );
}


int Hunk_HideTempMemory( void )
{
	int mark;

#line 1785
	assert( Sys_IsMainThread() );
#line 1779
	mark = hunk_low.permanent;
	hunk_low.permanent = hunk_low.temp;

	return mark;
}

void Hunk_ShowTempMemory( int mark )
{
#line 1801
	assert( Sys_IsMainThread() );
#line 1788
	Hunk_CheckTempMemoryClear();
	hunk_low.permanent = mark;
}

int Hunk_HideTempMemoryHigh( void )
{
	int mark;

#line 1818
	assert( Sys_IsMainThread() );
#line 1797
	mark = hunk_high.permanent;
	hunk_high.permanent = hunk_high.temp;

	return mark;
}

void Hunk_ShowTempMemoryHigh( int mark )
{
#line 1834
	assert( Sys_IsMainThread() );
#line 1806
	Hunk_CheckTempMemoryHighClear();
	hunk_high.permanent = mark;
}

static int LargeLocalBegin( int size );

#line 1821
static void LargeLocalEnd( int startPos );

#line 1826
static void *LargeLocalGetBuf( int startPos );

#line 1846
void LargeLocalReset( void );



