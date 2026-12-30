#include "qcommon.h"
#ifdef NDEBUG
#include "../universal/assertive.h"
#define NO_TRANSLATE "\x15"
#else
#include "../universal/com_memory.h"
#include "../universal/dvar.h"
#include "../universal/com_files.h"
#include "../../EffectsEd/GfxFakeImports.h"
#define NO_TRANSLATE
#endif

#define BSP_IDENT   (('P' << 24) + ('S' << 16) + ('B' << 8) + 'I')
#define BSP_VERSION 4
#define BSP_LUMPS   39

struct BspLump
{
	int filelen;
	int fileofs;
};

struct BspHeader
{
	int ident;
	int version;
	BspLump lumps[BSP_LUMPS];
};

struct comBspGlob_t
{
	BspHeader *header;
	int fileSize;
	int checksum;
#ifdef NDEBUG
	int unused;
#endif
};

static comBspGlob_t comBspGlob;

bool Com_IsBspLoaded()
{
	return comBspGlob.header != NULL;
}

void *Com_GetBsp( int *size, int *checksum )
{
#line 27
	assert(Com_IsBspLoaded());
	if ( size )
	{
		*size = comBspGlob.fileSize;
	}
	if ( checksum )
	{
		*checksum = comBspGlob.checksum;
	}
	return comBspGlob.header;
}

void Com_LoadBsp( const char *filename )
{
	int bytesRead;
	int lumpIndex;
	int h;

	assert(filename);
	assert(!Com_IsBspLoaded());

	comBspGlob.fileSize = FS_FOpenFileRead(filename, &h, 0);

	if ( !h )
	{
		Com_Error(ERR_DROP, va("EXE_ERR_COULDNT_LOAD" NO_TRANSLATE "%s", filename));
	}

	comBspGlob.header = (BspHeader *)Z_MallocGarbage(comBspGlob.fileSize);
	bytesRead = FS_Read(comBspGlob.header, comBspGlob.fileSize, h);
	FS_FCloseFile(h);

	if ( bytesRead != comBspGlob.fileSize || comBspGlob.fileSize < sizeof(BspHeader) )
	{
		Z_Free(comBspGlob.header);
		Com_Error(ERR_DROP, va("EXE_ERR_COULDNT_LOAD" NO_TRANSLATE "%s", filename));
	}

	comBspGlob.checksum = Com_BlockChecksum(comBspGlob.header, comBspGlob.fileSize);

	comBspGlob.header->ident = LittleLong(comBspGlob.header->ident);
	comBspGlob.header->version = LittleLong(comBspGlob.header->version);

	if ( comBspGlob.header->ident != BSP_IDENT || comBspGlob.header->version != BSP_VERSION )
	{
		Z_Free(comBspGlob.header);
		Com_Error(ERR_DROP, va("EXE_ERR_WRONG_MAP_VERSION_NUM" NO_TRANSLATE "%s", filename));
	}

	for ( lumpIndex = 0; lumpIndex != BSP_LUMPS; lumpIndex++ )
	{
		comBspGlob.header->lumps[lumpIndex].filelen = LittleLong(comBspGlob.header->lumps[lumpIndex].filelen);
		comBspGlob.header->lumps[lumpIndex].fileofs = LittleLong(comBspGlob.header->lumps[lumpIndex].fileofs);
	}

#line 83
	assert(Com_IsBspLoaded());
}

void Com_UnloadBsp()
{
#line 89
	assert(Com_IsBspLoaded());
	Z_Free(comBspGlob.header);
	comBspGlob.header = NULL;
}

void Com_CleanupBsp()
{
	if ( Com_IsBspLoaded() )
	{
		Com_UnloadBsp();
#line 107
		assert(!Com_IsBspLoaded());
	}
}
