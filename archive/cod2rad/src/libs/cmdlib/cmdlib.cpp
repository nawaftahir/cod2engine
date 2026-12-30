// cmdlib.cpp: Q3Radiant libs/cmdlib/cmdlib.cpp + common/cmdlib.c

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../../src/universal/q_shared.h"
// errno as <errno.h> declares it for /MT
extern "C" int *__cdecl _errno(void);
#undef errno
#define errno (*_errno())
#include <ctype.h>
#include <time.h>
#include <stdarg.h>
#include <direct.h>

#include "../../src/universal/assertive.h"
#include "../../src/universal/dvar.h"
#include "../../src/universal/com_files.h"

#define MEM_BLOCKSIZE 4096
#define PATHSEPERATOR '/'

typedef void (*PFN_ERR)(const char *pFormat, va_list argptr);
typedef void (*PFN_PRINTF)(const char *pFormat, va_list argptr);
typedef void (*PFN_ERR_NUM)(int nErr, const char *pFormat, va_list argptr);
typedef void (*PFN_PRINTF_NUM)(int nErr, const char *pFormat, va_list argptr);

static PFN_ERR g_pfnError = NULL;
static PFN_PRINTF g_pfnPrintf = NULL;
static PFN_ERR_NUM g_pfnErrorNum = NULL;
static PFN_PRINTF_NUM g_pfnPrintfNum = NULL;






extern "C" void Error(const char *pFormat, ...)
{
	if (g_pfnError)
	{
		va_list arg_ptr;
		va_start(arg_ptr, pFormat);
		g_pfnError(pFormat, arg_ptr);
		va_end(arg_ptr);
	}
}

void Printf(const char *pFormat, ...)
{
  if (g_pfnPrintf)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnPrintf(pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void ErrorNum(int nErr, const char *pFormat, ...)
{
  if (g_pfnErrorNum)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnErrorNum(nErr, pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void PrintfNum(int nErr, const char *pFormat, ...)
{
  if (g_pfnPrintfNum)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnPrintfNum(nErr, pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void SetErrorHandler(PFN_ERR pe)
{
	g_pfnError = pe;
}

void SetPrintfHandler(PFN_PRINTF pe)
{
  g_pfnPrintf = pe;
}

void SetErrorHandlerNum(PFN_ERR_NUM pe)
{
  g_pfnErrorNum = pe;
}

void SetPrintfHandler(PFN_PRINTF_NUM pe)
{
  g_pfnPrintfNum = pe;
}

static void *qblockmalloc(int nSize)
{
	void *b;
	int nAllocSize = nSize % MEM_BLOCKSIZE;
	if (nAllocSize > 0)
	{
		nSize += MEM_BLOCKSIZE - nAllocSize;
	}
	b = malloc(nSize);
	memset(b, 0, nSize);
	return b;
}

void* qmalloc (size_t nSize)
{
	void *b;
	b = malloc(nSize + 1);
	memset (b, 0, nSize);
	return b;
}

int Q_filelength(FILE *f)
{
	int pos;
	int end;

	pos = ftell(f);
	fseek(f, 0, SEEK_END);
	end = ftell(f);
	fseek(f, pos, SEEK_SET);

	return end;
}

FILE *SafeOpenWrite(const char *filename)
{
	FILE *f;

	f = fopen(filename, "wb");

	if (!f)
		Error("Error opening %s: %s", filename, strerror(errno));

	return f;
}

extern "C" FILE *SafeOpenRead(const char *filename)
{
	FILE *f;

	f = fopen(filename, "rb");

	if (!f)
		Error("Error opening %s: %s", filename, strerror(errno));

	return f;
}

extern "C" void SafeRead(FILE *f, void *buffer, int count)
{
	size_t read;
#line 171
	assertMsg((count > 0), "(count) = %i", count);
	read = fread(buffer, 1, count, f);
	if (read != count)
		Error("File read failure - read %i of %i bytes", read, count);
}

extern "C" void SafeWrite(FILE *f, const void *buffer, int count)
{
	size_t wrote;
#line 182
	assertMsg((count >= 0), "(count) = %i", count);
	wrote = fwrite(buffer, 1, count, f);
	if (wrote != count)
		Error("File write failure - wrote %i of %i bytes", wrote, count);
}

extern "C" int LoadFile(const char *filename, void **bufferptr)
{
	FILE *f;
	int length;
	void *buffer;

	*bufferptr = NULL;

	if (filename == NULL || strlen(filename) == 0)
		return -1;

	f = fopen(filename, "rb");
	if (!f)
		return -1;
	length = Q_filelength(f);
	buffer = qblockmalloc(length + 1);
	((char *)buffer)[length] = 0;
	SafeRead(f, buffer, length);
	fclose(f);

	*bufferptr = buffer;
	return length;
}

/*
==============
LoadFileNoCrash

returns -1 length if not present
==============
*/
int    LoadFileNoCrash (const char *filename, void **bufferptr)
{
	FILE	*f;
	int    length;
	void    *buffer;

	f = fopen (filename, "rb");
	if (!f)
		return -1;
	length = Q_filelength (f);
	buffer = qmalloc (length+1);
	((char *)buffer)[length] = 0;
	SafeRead (f, buffer, length);
	fclose (f);

	*bufferptr = buffer;
	return length;
}


/*
==============
SaveFile
==============
*/
void    SaveFile (const char *filename, void *buffer, int count)
{
	FILE	*f;

	f = SafeOpenWrite (filename);
	SafeWrite (f, buffer, count);
	fclose (f);
}

void DefaultExtension (char *path, char *extension)
{
	char    *src;
//
// if path doesn't have a .EXT, append extension
// (extension should include the .)
//
	src = path + strlen(path) - 1;

	while (*src != PATHSEPERATOR && src != path)
	{
		if (*src == '.')
			return;                 // it has an extension
		src--;
	}

	strcat (path, extension);
}


void DefaultPath (char *path, char *basepath)
{
	char    temp[128];

	if (path[0] == PATHSEPERATOR)
		return;                   // absolute path location
	strcpy (temp,path);
	strcpy (path,basepath);
	strcat (path,temp);
}


void    StripFilename (char *path)
{
	int             length;

	length = strlen(path)-1;
	while (length > 0 && path[length] != PATHSEPERATOR)
		length--;
	path[length] = 0;
}


void StripExtension(char *path)
{
	int length;

	length = I_strlen(path) - 1;
	while (length > 0 && path[length] != '.')
	{
		length--;
		if (path[length] == '/')
			return;
	}
	if (length)
		path[length] = 0;
}

/*
====================
Extract file parts
====================
*/
void ExtractFilePath (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != PATHSEPERATOR)
		src--;

	memcpy (dest, path, src-path);
	dest[src-path] = 0;
}

void ExtractFileName (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != '/' 
		 && *(src-1) != '\\' )
		src--;

	while (*src)
	{
		*dest++ = *src++;
	}
	*dest = 0;
}

void ExtractFileBase (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != '/' 
		 && *(src-1) != '\\' )
		src--;

	while (*src && *src != '.')
	{
		*dest++ = *src++;
	}
	*dest = 0;
}

void ExtractFileExtension (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a . or the start
//
	while (src != path && *(src-1) != '.')
		src--;
	if (src == path)
	{
		*dest = 0;	// no extension
		return;
	}

	strcpy (dest,src);
}


void ConvertDOSToUnixName( char *dst, const char *src )
{
	while ( *src )
	{
		if ( *src == '\\' )
			*dst = '/';
		else
			*dst = *src;
		dst++; src++;
	}
	*dst = 0;
}


char* StrDup(char* pStr)
{ 
  if (pStr)
  {
    return strcpy(new char[strlen(pStr)+1], pStr); 
  }
  return NULL;
}

char* StrDup(const char* pStr)
{ 
  if (pStr)
  {
    return strcpy(new char[strlen(pStr)+1], pStr); 
  }
  return NULL;
}

static int verbose = 0;
HWND hwndOut = NULL;
qboolean lookedForServer = qfalse;
UINT wm_BroadcastCommand = -1;

// stripped from cod2rad; text from retail cod2map 0x40cd90
void _printf(const char *format, ...)
{
	va_list argptr;
	char text[4096];
	ATOM a;

	va_start(argptr, format);
	vsprintf(text, format, argptr);
	va_end(argptr);

	printf(text);

	if (!lookedForServer)
	{
		lookedForServer = qtrue;
		hwndOut = FindWindowA(NULL, "CoD2Map Process Server");
		if (hwndOut)
			wm_BroadcastCommand = RegisterWindowMessageA("Q3MPS_BroadcastCommand");
	}
	if (hwndOut)
	{
		a = GlobalAddAtomA(text);
		PostMessageA(hwndOut, wm_BroadcastCommand, 0, (LPARAM)a);
	}
}

void qprintf(const char *format, ...)
{
	va_list argptr;

	if (!verbose)
		return;

	va_start(argptr, format);
	vprintf(format, argptr);
	va_end(argptr);
}

char qdir[1024];
char gamedir[1024];
char writedir[1024];
char com_token[1024]; // unreferenced; q3map cmdlib globals, name hash puts it first like retail 0x4617c0

const char *FindPrevDirComponent(const char *path, const char *pos)
{
#line 515
	assert(path);
	if (!pos)
		return NULL;
#line 520
	assert(pos >= path);
#line 521
	assert(*pos == '\0' || pos == path || pos[-1] == '/');
	if (pos == path)
		return NULL;

	do
	{
		pos--;
	} while (pos != path && pos[-1] != '/');

	return pos;
}

void CreatePathFromMaps(const char *path)
{
	char fullpath[1024];
	int len;
	int i;
	const char *baseDir;
	int mapsLen;
	const char *pos;
	const char *prev;

	len = GetFullPathNameA(path, sizeof(fullpath), fullpath, NULL);
	if (len <= 0 || len >= sizeof(fullpath))
		Error("couldn't get full path for '%s'\n", path);

	for (i = 0; i < len; i++)
	{
		if (fullpath[i] == '\\')
			fullpath[i] = '/';
	}

	baseDir = "maps";
	mapsLen = I_strlen(baseDir);
	pos = fullpath + strlen(fullpath);
	do
	{
		pos = FindPrevDirComponent(fullpath, pos);
		if (!pos)
			Error("No '%s' in '%s'\n", baseDir, fullpath);
	} while (strnicmp(pos, baseDir, mapsLen) || (pos[mapsLen] != '\0' && pos[mapsLen] != '/'));

	prev = FindPrevDirComponent(fullpath, pos);
	if (!prev || prev == fullpath)
		Error("There should be two folders below '%s' in a proper install\n", baseDir);

	len = prev - fullpath;
	memcpy(qdir, fullpath, len);
	qdir[len] = '\0';

	i = 0;
	while (prev[i] != '/' && prev[i])
	{
		gamedir[i] = prev[i];
		i++;
	}
	gamedir[i] = '/';
	gamedir[i + 1] = '\0';

	qprintf("gamedir: %s\n", gamedir);

	if (!writedir[0])
	{
		strcpy(writedir, gamedir);
	}
	else
	{
		len = strlen(writedir);
		if (writedir[len - 1] != '/')
		{
			writedir[len] = '/';
			writedir[len + 1] = 0;
		}
	}
}

void SetQdirFromPath(char *path, const char *baseDirName, const char *newBaseDir)
{
	char temp[1024];
	char *c;
	const char *sep;
	int len;

	len = strlen(baseDirName);
	for (c = path + strlen(path) - 1; c != path; c--)
	{
		size_t i;

		if (!I_strnicmp(c, baseDirName, len))
		{
			sep = c + len;
			while (*sep && *sep != '/' && *sep != '\\')
				sep++;
			memset(temp, 0, sizeof(temp));
			strncpy(temp, path, c - path);
			strcat(temp, newBaseDir);
			strcat(temp, sep);
			for (i = 0; i < strlen(qdir); i++)
			{
				if (temp[i] == '\\')
					temp[i] = '/';
			}
			strcpy(path, temp);
		}
	}
}

void Q_getwd(char *out);

char *ExpandArg(const char *path)
{
	static char full[1024];

	if (path[0] != '/' && path[0] != '\\' && path[1] != ':')
	{
		Q_getwd(full);
		strcat(full, path);
	}
	else
	{
		strcpy(full, path);
	}
	return full;
}

char *ExpandPath(const char *path)
{
	static char full[1024];

	if (!qdir)
		Error("ExpandPath called without qdir set");

	if (path[0] == '/' || path[0] == '\\' || path[1] == ':')
	{
		strcpy(full, path);
		return full;
	}
	sprintf(full, "%s%s", qdir, path);
	return full;
}

char *ExpandGamePath(const char *path)
{
	static char full[1024];

	if (!qdir)
		Error("ExpandGamePath called without qdir set");

	if (path[0] == '/' || path[0] == '\\' || path[1] == ':')
	{
		strcpy(full, path);
		return full;
	}
	sprintf(full, "%s%s", gamedir, path);
	return full;
}

extern "C" char *copystring(const char *s)
{
	char *b;

	b = (char *)malloc(strlen(s) + 1);
	strcpy(b, s);
	return b;
}

double I_FloatTime(void)
{
	time_t t;

	time(&t);

	return t;
}

void Q_getwd(char *out)
{
	int i = 0;

	_getcwd(out, 256);
	strcat(out, "\\");
	while (out[i])
	{
		if (out[i] == '\\')
			out[i] = '/';
		i++;
	}
}

#ifndef _WIN64 // the 64-bit exe has this in a file of its own, linked last
// installDir -> fs_basepath, baseGame -> fs_basegame, game -> fs_game
void InitFilesystem(const char *installDir, const char *game, const char *baseGame)
{
	Swap_Init();
	Dvar_Init();
	if (installDir)
		Dvar_SetFromStringByName("fs_basepath", installDir);
	if (baseGame)
		Dvar_SetFromStringByName("fs_basegame", baseGame);
	if (game)
		Dvar_SetFromStringByName("fs_game", game);
	FS_InitFilesystem();
}

#include <new>
#endif

/* stand-in, text unknown: both Rich headers count runtime objects that no surviving code uses. One oldnames alias
   (strlwr), operator new[] and delete[], and C objects: 1 in the 32-bit exe, 3 in the 64-bit one. fprintf (1 and 2)
   with feof (a macro in the 7.1 headers, so 0 and 1) gives both counts. Stripped by /OPT:REF, so no code ships. */
void UNNAMED_CmdlibStripped(FILE *f, char *text)
{
	char *copy = new char[strlen(text) + 1];
	strcpy(copy, text);
	strlwr(copy);
	if (!feof(f))
		fprintf(f, "%s\n", copy);
	delete[] copy;
}

