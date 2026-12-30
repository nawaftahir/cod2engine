#ifdef COD2SP
#include <windows.h>
#endif
#include "../qcommon/qcommon.h"
#ifndef NDEBUG
#include "dvar.h"
#endif
#include "com_files.h"
#include "com_memory.h"
#include "assertive.h"
#ifndef NDEBUG
#ifndef COD2MAP
#include "../script/scr_stringlist.h"
#endif
#include <windows.h>
#endif

#define HUNK_MAX_ALIGNEMT 4096

#ifdef NDEBUG
#define NO_TRANSLATE "\x15"
#else
#define NO_TRANSLATE ""
#define strcasecmp stricmp
#ifndef COD2MAP
#define I_strlen strlen
#endif
#endif

#ifdef NDEBUG
extern "C" void Hunk_Clear( void );
void *Hunk_AllocAlignInternal( int size, int alignment );
void *Hunk_AllocLowAlignInternal( int size, int alignment );
#define Hunk_CheckTempMemoryClear()
#define Hunk_CheckTempMemoryHighClear()
#else
void Hunk_CheckTempMemoryClear( void );
void Hunk_CheckTempMemoryHighClear( void );
#endif

static fileData_t *com_fileDataHashTable[FILEDATA_HASH_SIZE];
static fileData_t *com_hunkData;
#if defined(NDEBUG) && !defined(COD2SP)
dvar_t *com_dedicated;
#endif

#ifdef NDEBUG
static int g_largeLocalPos = 0;
#ifdef _WIN32
static char mem_unreferenced0[0x58] __attribute__((aligned(4)));
#endif
#ifdef COD2SP
ALIGNED(128) static byte g_largeLocalBuf[0x80000];
#else
ALIGNED(128) static byte g_largeLocalBuf[0x100000];
#endif
#else
int g_largeLocalPos;
__declspec(align(4)) static char mem_unreferenced0[0x58];
static byte g_largeLocalBuf[0x100000];
#endif
static int mem_unreferenced1;
#ifdef COD2SP
// original names unknown
int marker_com_memory, memUnref10;
#endif

static hunkUsed_t hunk_low;
static hunkUsed_t hunk_high;
static byte *s_hunkData = NULL;
static byte *s_origHunkData = NULL;
static int s_hunkTotal;
#ifndef NDEBUG
int marker_com_memory;
#endif

void Z_FreeInternal( void *ptr )
{
	free( ptr );
}

void Z_VirtualFreeInternal( void *ptr )
{
#ifdef _WIN32
	VirtualFree( ptr, 0, MEM_RELEASE );
#else
	free( ptr );
#endif
}

// original name unknown
static void Z_FreeRaw( void *ptr );

void Z_VirtualDecommitInternal( void *ptr, int size )
{
#ifdef _WIN32
	VirtualFree( ptr, size, MEM_DECOMMIT );
#else
	free( ptr );
#endif
}

static void Z_MallocFailed( int size )
{
#if !defined(NDEBUG)
#line 222
	assertFail( 0, "Z_Malloc: failed to allocate %d bytes", size );
	Com_Printf( "Z_Malloc: failed to allocate %d bytes\n", size );
	Com_Error( ERR_FATAL, "Z_Malloc: EXE_ERR_OUT_OF_MEMORY" );
#elif defined(_WIN32)
	Sys_OutOfMemErrorInternal( ".\\universal\\com_memory.cpp", 220 );
#else
	Sys_OutOfMemErrorInternal( "universal/com_memory.cpp", 228 );
#endif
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


void *Z_TryVirtualAllocInternal( int size )
{
#ifdef _WIN32
	return VirtualAlloc( NULL, size, MEM_COMMIT, PAGE_READWRITE );
#else
	return calloc( 1, size );
#endif
}

void *Z_VirtualAllocInternal( unsigned int size )
{
	void *buf;

	buf = Z_TryVirtualAllocInternal( size );
	if ( !buf )
	{
#if !defined(NDEBUG)
#line 526
		assertFail( 0, "Z_VirtualAlloc: failed to allocate %d bytes", size );
		Com_Printf( "Z_VirtualAlloc: failed to allocate %d bytes\n", size );
		Com_Error( ERR_FATAL, "Z_VirtualAlloc: EXE_ERR_OUT_OF_MEMORY" );
#elif defined(_WIN32)
		Sys_OutOfMemErrorInternal( ".\\universal\\com_memory.cpp", 524 );
#else
		Sys_OutOfMemErrorInternal( "universal/com_memory.cpp", 536 );
#endif
	}

	return buf;
}

// original name unknown
#ifndef NDEBUG
extern "C" void *Z_VirtualReserveInternal( int size );
#endif

void *Z_VirtualReserveInternal( int size )
{
#ifdef _WIN32
	return VirtualAlloc( NULL, size, MEM_RESERVE, PAGE_READWRITE );
#else
	return calloc( 1, size );
#endif
}

void Z_VirtualCommitInternal( void *ptr, int size )
{
#ifdef _WIN32
	if ( !VirtualAlloc( ptr, size, MEM_COMMIT, PAGE_READWRITE ) )
	{
#if !defined(NDEBUG)
#line 551
		assertFail( 0, "Z_VirtualCommit: failed to allocate %d bytes", size );
		Com_Printf( "Z_VirtualCommit: failed to allocate %d bytes\n", size );
		Com_Error( ERR_FATAL, "Z_VirtualCommit: EXE_ERR_OUT_OF_MEMORY" );
#else
		Sys_OutOfMemErrorInternal( ".\\universal\\com_memory.cpp", 549 );
#endif
	}
#else
	memset( ptr, 0, size );
#endif
}




char *CopyStringInternal( const char *in )
{
	char *out;

	out = (char *)Z_MallocInternal( I_strlen( in ) + 1 );
	strcpy( out, in );

	return out;
}


void ReplaceStringInternal( const char **str, const char *in )
{
	char *s;
	unsigned int len;

	len = I_strlen( in );
	s = (char *)*str;

	if ( s && strlen( s ) < len )
	{
		Z_FreeInternal( s );
		s = NULL;
	}

	if ( !s )
	{
		s = (char *)Z_MallocInternal( len + 1 );
		*str = s;
	}

	strcpy( s, in );
}



#ifdef NDEBUG
void Com_Meminfo_f( void )
{
	Com_Printf( "%8i bytes total hunk\n", s_hunkTotal );
	Com_Printf( "\n" );
	Com_Printf( "%8i low permanent\n", hunk_low.permanent );
	if ( hunk_low.temp != hunk_low.permanent )
		Com_Printf( "%8i low temp\n", hunk_low.temp );
	Com_Printf( "\n" );
	Com_Printf( "%8i high permanent\n", hunk_high.permanent );
	if ( hunk_high.temp != hunk_high.permanent )
		Com_Printf( "%8i high temp\n", hunk_high.temp );
	Com_Printf( "\n" );
	Com_Printf( "%8i total hunk in use\n", hunk_low.permanent + hunk_high.permanent );
	Com_Printf( "\n" );
}

extern "C" void Com_TouchMemory( void )
{
	int start;
	int end;
	int i;
	int j;
	int sum;

	start = Sys_MilliSeconds();

	sum = 0;

	j = hunk_low.permanent >> 2;
	for ( i = 0; i < j; i += 64 )
	{
		sum += ((int *)s_hunkData)[i];
	}

	i = ( s_hunkTotal - hunk_high.permanent ) >> 2;
	j = hunk_high.permanent >> 2;
	for ( ; i < j; i += 64 )
	{
		sum += ((int *)s_hunkData)[i];
	}

	end = Sys_MilliSeconds();

	Com_Printf( "Com_TouchMemory: %i msec. Using sum: %d\n", end - start, sum );
}
#endif

void Com_InitHunkMemory( void )
{
#ifdef NDEBUG
	dvar_t *com_hunkMegs;

	if ( FS_LoadStack() != 0 )
		Com_Error( ERR_FATAL, "\x15" "Hunk initialization failed. File system load stack not zero" );

#ifdef COD2SP
	com_hunkMegs = Dvar_RegisterInt( "com_hunkMegs", 200, 80, 512, DVAR_ARCHIVE | DVAR_LATCH | DVAR_SYS_EXE );
	s_hunkTotal = com_hunkMegs->current.integer * 1024 * 1024;
#else
	com_hunkMegs = Dvar_RegisterInt( "com_hunkMegs", 160, 1, 512, DVAR_ARCHIVE | DVAR_LATCH | DVAR_SYS_EXE );

	if ( com_hunkMegs->current.integer < 80 )
	{
		Com_Printf( "Minimum com_hunkMegs for a dedicated server is %i, allocating %i megs.\n", 80, 80 );
		s_hunkTotal = 80 * 1024 * 1024;
	}
	else
	{
		s_hunkTotal = com_hunkMegs->current.integer * 1024 * 1024;
	}
#endif

#ifdef _WIN32
	s_hunkData = (byte *)VirtualAlloc( NULL, s_hunkTotal, MEM_COMMIT, PAGE_READWRITE );
#else
	s_hunkData = (byte *)calloc( 1, s_hunkTotal );
#endif

	if ( !s_hunkData )
#ifdef _WIN32
		Sys_OutOfMemErrorInternal( ".\\universal\\com_memory.cpp", 847 );
#else
		Sys_OutOfMemErrorInternal( "universal/com_memory.cpp", 869 );
#endif

	s_origHunkData = s_hunkData;
	Hunk_Clear();
	Cmd_AddCommand( "meminfo", Com_Meminfo_f );
#else
#line 801
	assert( Sys_IsMainThread() );
	assert( !s_hunkData );

	if ( FS_LoadStack() != 0 )
		Com_Error( ERR_FATAL, NO_TRANSLATE "Hunk initialization failed. File system load stack not zero" );

	const dvar_t *com_hunkMegs = Dvar_RegisterInt(
		"com_hunkMegs",
		176,
		128,
		512,
		DVAR_ARCHIVE | DVAR_LATCH | DVAR_SYS_EXE );

	s_hunkTotal = com_hunkMegs->current.integer << 20;
	s_hunkData = (byte *)VirtualAlloc( NULL, s_hunkTotal, MEM_COMMIT, PAGE_READWRITE );
	if ( !s_hunkData )
		Com_Error( ERR_FATAL, va( "EXE_ERR_HUNK_ALLOC_FAILED%i", s_hunkTotal / 0x100000 ) );

	memset( s_hunkData, 0xce, s_hunkTotal );
	s_origHunkData = s_hunkData;
	Hunk_Clear();
#endif
}

void Hunk_Shutdown( void )
{
#line 879
	assert( Sys_IsMainThread() );
	assert(s_hunkData);
	assert(s_origHunkData);
#ifdef NDEBUG
#ifdef _WIN32
	VirtualFree( s_origHunkData, 0, MEM_RELEASE );
#else
	free( s_origHunkData );
#endif
#else
	Z_VirtualFreeInternal( s_origHunkData );
#endif
	s_hunkData = NULL;
	s_origHunkData = NULL;
	s_hunkTotal = 0;
	memset( &hunk_low, 0, sizeof( hunk_low ) );
	memset( &hunk_high, 0, sizeof( hunk_high ) );
}

#ifndef NDEBUG
static
#endif
void *Hunk_FindDataForFileInternal( int type, const char *name, int hash )
{
	fileData_t *searchFileData;

	for ( searchFileData = com_fileDataHashTable[hash]; searchFileData; searchFileData = searchFileData->next )
	{
		if ( searchFileData->type != type )
			continue;

		if ( !strcasecmp( searchFileData->name, name ) )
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

qboolean Hunk_DataOnHunk( void *data )
{
#line 941
	assert( Sys_IsMainThread() );
	assert(s_hunkData);
	if ( data < s_hunkData )
		return 0;

	if ( data >= &s_hunkData[s_hunkTotal] )
		return 0;

	return 1;
}

const char *Hunk_SetDataForFile( int type, const char *name, void *data, void *(*alloc)(int) )
{
	int hash;
	fileData_t *fileData;

#line 964
	assert( Sys_IsMainThread() );
	hash = FS_HashFileName( name, FILEDATA_HASH_SIZE );

	assert( !Hunk_FindDataForFileInternal( type, name, hash ) );
	fileData = (fileData_t *)alloc( I_strlen( name ) + sizeof( fileData_t ) );
	fileData->data = data;
	fileData->type = type;
#line 977
	assert( type == fileData->type );
	strcpy( fileData->name, name );
	fileData->next = com_fileDataHashTable[hash];
	com_fileDataHashTable[hash] = fileData;

	return fileData->name;
}

void Hunk_AddData( int type, void *data, void *(*alloc)(int) )
{
	fileData_t *fileData;
#line 995
	assert( Sys_IsMainThread() );
	fileData = (fileData_t *)alloc( sizeof( fileData_t ) - 1 );
	fileData->data = data;
	fileData->type = type;
#line 1005
	assert(type == fileData->type);
	fileData->next = com_hunkData;
	com_hunkData = fileData;
}

void Hunk_OverrideDataForFile( int type, const char *name, void *data )
{
	int hash;
	fileData_t *searchFileData;

#line 1022
	assert( Sys_IsMainThread() );
	hash = FS_HashFileName( name, FILEDATA_HASH_SIZE );

	for ( searchFileData = com_fileDataHashTable[hash]; searchFileData; searchFileData = searchFileData->next )
	{
		if ( searchFileData->type != type )
			continue;

		if ( !strcasecmp( searchFileData->name, name ) )
		{
			searchFileData->data = data;
			return;
		}
	}

	assertFailMsg( 0, "Hunk_OverrideDataForFile: could not find data" );
}


#ifndef NDEBUG
static
#endif
void Hunk_ClearDataFor( fileData_t **pFileData, unsigned char *low, unsigned char *high )
{
	fileData_t *fileData;
#ifdef NDEBUG
	void *data;
#endif

#line 1052
	assert( Sys_IsMainThread() );

	while ( *pFileData )
	{
		fileData = *pFileData;

		if ( fileData < (fileData_t *)low || fileData >= (fileData_t *)high )
		{
			pFileData = &fileData->next;
		}
		else
		{
			*pFileData = fileData->next;
#ifdef NDEBUG
			data = fileData->data;

			switch ( fileData->type )
			{
			case FILEDATA_XMODELPARTS:
				XModelPartsFree( (XModelParts *)data );
				break;
			case FILEDATA_XMODEL:
				XModelFree( (XModel *)data );
				break;
			case FILEDATA_XANIM:
				XAnimFree( (XAnimParts *)data );
				break;
			case FILEDATA_XANIMLIST:
				XAnimFreeList( (XAnim *)data );
				break;
			}
#endif
		}
	}
}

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

#ifndef NDEBUG
static
#endif
void DB_EnumXAssetsFor( fileData_t *fileData, int fileDataType, void (*func)(XAssetHeader, void *), void *inData )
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

void Hunk_ClearToMark( int mark )
{
#line 1226
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryHighClear();
	hunk_high.permanent = hunk_high.temp = mark;
	Hunk_ClearData();
}

int Hunk_SetMarkLow( void )
{
#line 1246
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryClear();
	return hunk_low.permanent;
}

void Hunk_ClearToMarkLow( int mark )
{
#line 1261
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryClear();
	hunk_low.permanent = hunk_low.temp = mark;
	Hunk_ClearData();
}
void Hunk_Clear( void )
{
#line 1282
	assert( Sys_IsMainThread() );
	hunk_low.permanent = 0;
	hunk_low.temp = 0;
	hunk_high.permanent = 0;
	hunk_high.temp = 0;
	Hunk_ClearData();
}
extern "C" int Hunk_Used( void )
{
#line 1308
	assert( Sys_IsMainThread() || Sys_IsRenderThread() );
	return hunk_low.permanent + hunk_high.permanent;
}

void *Hunk_AllocInternal( int size )
{
#line 1333
	assert( Sys_IsMainThread() );
	return Hunk_AllocAlignInternal( size, 32 );
}

void *Hunk_AllocAlignInternal( int size, int alignment )
{
	void *buf;
#line 1366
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
		    NO_TRANSLATE "Hunk_AllocAlign failed on %i bytes (total %i MB, low %i MB, high %i MB)",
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

void *Hunk_AllocateTempMemoryHighInternal( int size )
{
	void *buf;
#line 1425
	assert( Sys_IsMainThread() );
	assert(s_hunkData);
	hunk_high.temp += size;
	hunk_high.temp = PAD( hunk_high.temp, 16 );

	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    NO_TRANSLATE "Hunk_AllocateTempMemoryHigh: failed on %i bytes (total %i MB, low %i MB, high %i MB)",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ) );
	}

	buf = s_hunkData + s_hunkTotal - hunk_high.temp;


#line 1445
	assert(!(((int)buf) & 15));
	return buf;
}

void Hunk_ClearTempMemoryHigh( void )
{
#line 1463
	assert( Sys_IsMainThread() );
	hunk_high.temp = hunk_high.permanent;
}

void *Hunk_AllocLowInternal( int size )
{
#line 1492
	assert( Sys_IsMainThread() );
	return Hunk_AllocLowAlignInternal( size, 32 );
}

void *Hunk_AllocLowAlignInternal( int size, int alignment )
{
	void *buf;
#line 1525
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
		    NO_TRANSLATE "Hunk_AllocLowAlign failed on %i bytes (total %i MB, low %i MB, high %i MB)",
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

void Hunk_ConvertTempToPermLowInternal( void )
{
#line 1578
	assert( Sys_IsMainThread() );
	assert( s_hunkData );

	assert( hunk_low.temp >= hunk_low.permanent );
	hunk_low.permanent = hunk_low.temp;
}

extern "C" void *Hunk_AllocateTempMemoryInternal( int size );
void *Hunk_AllocateTempMemoryInternal( int size )
{
	void *buf;
	hunkHeader_t *hdr;
	int prev_temp;
#line 1608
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
		    NO_TRANSLATE "Hunk_AllocateTempMemory: failed on %i bytes (total %i MB, low %i MB, high %i MB), needs %i more hunk bytes",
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

void *Hunk_ReallocateTempMemoryInternal( int size )
{
	void *buf;
#line 1666
	assert( Sys_IsMainThread() );
	assert( s_hunkData );
	hunk_low.temp = PAD( hunk_low.permanent, 32 );
	buf = &s_hunkData[hunk_low.temp];
	hunk_low.temp += size;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error(
		    ERR_DROP,
		    NO_TRANSLATE "Hunk_ReallocateTempMemory: failed on %i bytes (total %i MB, low %i MB, high %i MB)",
		    size,
		    s_hunkTotal / ( 1024 * 1024 ),
		    hunk_low.temp / ( 1024 * 1024 ),
		    hunk_high.temp / ( 1024 * 1024 ) );
	}
	return buf;
}

void Hunk_FreeTempMemory( void *buf )
{
	hunkHeader_t *hdr;

#line 1699
	assert( Sys_IsMainThread() );

	if ( !s_hunkData )
	{
		Z_FreeInternal( buf );
		return;
	}

	hdr = (hunkHeader_t *)buf - 1;
	if ( hdr->magic != HUNK_MAGIC )
		Com_Error( ERR_FATAL, NO_TRANSLATE "Hunk_FreeTempMemory: bad magic" );

	hdr->magic = HUNK_FREE_MAGIC;

#line 1717
	assert( hdr == (void *)( s_hunkData + ((hunk_low.temp - hdr->size + 15) & ~15) ) );
	hunk_low.temp -= hdr->size;
}

void Hunk_ClearTempMemory( void )
{
#line 1735
	assert( Sys_IsMainThread() );
	if ( s_hunkData )
		hunk_low.temp = hunk_low.permanent;
}

#ifndef NDEBUG
void Hunk_CheckTempMemoryClear( void )
{
#line 1755
	assert( Sys_IsMainThread() );
	assert( s_hunkData );
	assert( hunk_low.temp == hunk_low.permanent );
}
#endif

#ifndef NDEBUG
void Hunk_CheckTempMemoryHighClear( void )
{
#line 1768
	assert( Sys_IsMainThread() );
	assert( s_hunkData );
	assert( hunk_high.temp == hunk_high.permanent );
}
#endif


int Hunk_HideTempMemory( void )
{
	int mark;

#line 1785
	assert( Sys_IsMainThread() );
	mark = hunk_low.permanent;
	hunk_low.permanent = hunk_low.temp;

	return mark;
}

void Hunk_ShowTempMemory( int mark )
{
#line 1801
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryClear();
	hunk_low.permanent = mark;
}

int Hunk_HideTempMemoryHigh( void )
{
	int mark;

#line 1818
	assert( Sys_IsMainThread() );
	mark = hunk_high.permanent;
	hunk_high.permanent = hunk_high.temp;

	return mark;
}

void Hunk_ShowTempMemoryHigh( int mark )
{
#line 1834
	assert( Sys_IsMainThread() );
	Hunk_CheckTempMemoryHighClear();
	hunk_high.permanent = mark;
}

#ifdef NDEBUG
int LargeLocalBegin( int size )
{
	int startPos;

	size = ( size + 3 ) & ~3;
	startPos = g_largeLocalPos;
	g_largeLocalPos += size;

	return startPos;
}

void LargeLocalEnd( int startPos )
{
	g_largeLocalPos = startPos;
}

void *LargeLocalGetBuf( int startPos )
{
	return &g_largeLocalBuf[startPos];
}

LargeLocal::LargeLocal( int size )
{
	pos = LargeLocalBegin( size );
}

LargeLocal::~LargeLocal()
{
	LargeLocalEnd( pos );
}

void *LargeLocal::GetBuf()
{
	return LargeLocalGetBuf( pos );
}

void LargeLocalReset( void )
{
	g_largeLocalPos = 0;
}
#endif
