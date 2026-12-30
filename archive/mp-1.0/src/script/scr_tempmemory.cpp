#include "../qcommon/qcommon.h"
#include "script_public.h"

static int currentPos = 0;

void TempMemoryReset();
char *TempMalloc( int len );
char *TempMallocAlign( int len );
char *TempMallocAlignStrict( int len );
void TempMemorySetPos( char *pos );

void TempMemoryReset()
{
	currentPos = 0;
}

char *TempMalloc( int len )
{
	char *buf;
	int newPos;

	newPos = currentPos + len;
	buf = (char *)Hunk_ReallocateTempMemoryInternal( newPos ) + currentPos;
	currentPos = newPos;
	return buf;
}

char *TempMallocAlign( int len )
{
	return TempMalloc( len );
}

char *TempMallocAlignStrict( int len )
{
	return TempMalloc( len );
}

void TempMemorySetPos( char *pos )
{
	char *end;

	end = TempMalloc( 0 );
	currentPos -= end - pos;
	Hunk_ReallocateTempMemoryInternal( currentPos );
}

