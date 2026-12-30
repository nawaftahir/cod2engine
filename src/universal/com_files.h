#pragma once

#include "../zlib/unzip.h"
#if !defined(NDEBUG) && !defined(GFX_DLL)
#include "q_shared.h"
#include "dvar.h"
#endif

#define MAX_IWDFILES 1024
#define MAX_FILEHASH_SIZE 1024
#define MAX_FILE_HANDLES  64
#define MAX_ZPATH 256
#define NUM_IW_IWDS 25

#define BASEGAME "main"
#define DEMOGAME "demomain"

#if defined(DEDICATED) || (!defined(NDEBUG) && !defined(GFX_DLL))
#define CONFIG_NAME "config_mp_server.cfg"
#else
#ifdef COD2SP
#define CONFIG_NAME "config.cfg"
#define DEFAULT_CONFIG "default.cfg"
#endif
#ifndef COD2SP
#define CONFIG_NAME "config_mp.cfg"
#endif
#endif
#if !defined(NDEBUG) && !defined(GFX_DLL)
#define DEFAULT_CONFIG "default.cfg"
#else
#ifndef COD2SP
#define DEFAULT_CONFIG "default_mp.cfg"
#endif
#endif

enum FsThread
{
	FS_THREAD_MAIN = 0x0,
	FS_THREAD_STREAM = 0x1,
};

enum FsListBehavior_e
{
	FS_LIST_PURE_ONLY = 0x0,
	FS_LIST_ALL = 0x1,
};

enum fsMode_t
{
	FS_READ,
	FS_WRITE,
	FS_APPEND,
	FS_APPEND_SYNC
};

struct directory_t
{
	char path[MAX_OSPATH];
	char gamedir[MAX_OSPATH];
};

union qfile_gus
{
	FILE* o;
	unzFile z;
};

struct qfile_us
{
	qfile_gus file;
	qboolean unique;
};

struct fileInIwd_t
{
	unsigned long pos;
	char *name;
	fileInIwd_t *next;
};

struct iwd_t
{
	char iwdFilename[MAX_OSPATH];
	char iwdBasename[MAX_OSPATH];
	char iwdGamename[MAX_OSPATH];
	unzFile handle;
#if defined(NDEBUG) || defined(GFX_DLL)
#ifndef COD2SP
	int checksum;
	int pure_checksum;
#endif
#endif
	int numFiles;
	bool referenced;
	int hashSize;
	fileInIwd_t **hashTable;
	fileInIwd_t *buildBuffer;
};
#if defined(__i386__)
static_assert((sizeof(iwd_t) == 800), "ERROR: iwd_t size is invalid!");
#endif

struct fileHandleData_t
{
	qfile_us handleFiles;
	qboolean handleSync;
	int fileSize;
	int zipFilePos;
	iwd_t *zipFile;
	qboolean streamed;
	char name[MAX_ZPATH];
};
#if defined(__i386__)
static_assert((sizeof(fileHandleData_t) == 284), "ERROR: fileHandleData_t size is invalid!");
#endif

struct searchpath_t
{
	searchpath_t *next;
	iwd_t *pack;
	directory_t *dir;
	qboolean bLocalized;
	int language;
};
#if defined(__i386__)
static_assert((sizeof(searchpath_t) == 20), "ERROR: searchpath_t size is invalid!");
#endif

#ifndef TU_STATIC
#if defined(DEDICATED) || (!defined(NDEBUG) && !defined(GFX_DLL))
#define TU_STATIC static inline
#else
#define TU_STATIC inline
#endif
#endif

TU_STATIC FILE *FileWrapper_Open(const char *ospath, const char *mode)
{
	FILE* file;

	file = fopen(ospath, mode);

	if (file != (FILE*)-1)
	{
		return file;
	}

	return 0;
}

TU_STATIC int FileWrapper_Seek(FILE *h, int offset, int origin)
{
	switch (origin)
	{
	case SEEK_SET:
		return fseek(h, offset, SEEK_SET);
	case SEEK_CUR:
		return fseek(h, offset, SEEK_CUR);
	case SEEK_END:
		return fseek(h, offset, SEEK_END);
	}

	return 0;
}

TU_STATIC int FileWrapper_GetFileSize(FILE *h)
{
	int startPos;
	int fileSize;

	startPos = ftell(h);
	fseek(h, 0, SEEK_END);

	fileSize = ftell(h);
	fseek(h, startPos, SEEK_SET);

	return fileSize;
}

extern dvar_t* fs_ignoreLocalized;
extern int fs_numServerIwds;

qboolean FS_Initialized();
MAP_C long FS_HashFileName( const char *fname, int hashSize );
int FS_Seek( int f, int offset, int origin );
MAP_C int FS_Read(void *buffer, int len, fileHandle_t h);
extern "C" int FS_ReadFile(const char* qpath, void** buffer);
extern "C" void FS_FreeFile(void* buffer);
fileHandle_t FS_FOpenFileWrite(const char *filename);
fileHandle_t FS_OpenFileOverwrite(const char *qpath);
fileHandle_t FS_FOpenTextFileWrite(const char* filename);
fileHandle_t FS_FOpenFileAppend(const char *filename);
int FS_FOpenFileByMode(const char *qpath, fileHandle_t *f, fsMode_t mode);
void FS_Printf( fileHandle_t h, const char *fmt, ... );
void FS_Flush(fileHandle_t f);
int FS_Write(const void *buffer, int len, fileHandle_t h);
void FS_FCloseFile( fileHandle_t f );
void FS_Shutdown( int closemfp );
MAP_C void FS_InitFilesystem();
MAP_C int FS_LoadStack();
void FS_ShutdownServerIwdNames();
void FS_ShutdownServerReferencedIwds();
void FS_PureServerSetLoadedIwds(const char *paksums, const char *paknames);
int FS_FOpenFileRead(const char *filename, fileHandle_t *file, qboolean uniqueFILE);
int FS_SV_FOpenFileRead( const char *filename, fileHandle_t *fp );
int FS_SV_FOpenFileWrite( const char *filename );
void FS_AddIwdFilesForGameDirectory(const char *path, const char *pszGameFolder);
int FS_GetFileList(const char *path, const char *extension, FsListBehavior_e behavior, char *listbuf, int bufsize);
extern "C" char** FS_ListFiles(const char* path, const char* extension, FsListBehavior_e behavior, int* numfiles, int allocTrackType);
extern "C" void FS_FreeFileList( char **list, int allocTrackType );
void FS_ConvertPath(char *s);
#ifdef COD2RADIANT
bool FS_IsPathSepChar(char c);
#endif
int FS_WriteFile(const char* qpath, const void* buffer, int size);
qboolean FS_iwIwd(char *iwd, const char *base);
const char *FS_LoadedIwdNames();
const char *FS_ReferencedIwdNames();
const char *FS_ReferencedIwdChecksums();
const char *FS_LoadedIwdChecksums();
const char *FS_LoadedIwdPureChecksums();
qboolean FS_VerifyIwd( const char *iwd );
char *FS_GetMapBaseName(const char *mapname);
void FS_ClearIwdReferences();
void FS_Restart(int checksumFeed);
void FS_ResetFiles();
enum fsOrigin_t
{
	FS_SEEK_CUR,
	FS_SEEK_END,
	FS_SEEK_SET
};

extern dvar_t *fs_debug;
extern dvar_t *fs_cdpath;
extern dvar_t *fs_basepath;
extern dvar_t *fs_homepath;
extern dvar_t *fs_restrict;
extern dvar_t *fs_gameDirVar;
extern searchpath_t *fs_searchpaths;
extern fileHandleData_t fsh[MAX_FILE_HANDLES];
extern int fs_checksumFeed;
extern int fs_serverIwds[MAX_IWDFILES];
extern const char *fs_serverIwdNames[MAX_IWDFILES];
extern int fs_serverReferencedIwds[MAX_IWDFILES];
extern const char *fs_serverReferencedIwdNames[MAX_IWDFILES];
extern int fs_numServerReferencedIwds;
extern int fs_fakeChkSum;

void FS_BuildOSPath( const char *base, const char *game, const char *qpath, char *ospath );
void FS_CheckFileSystemStarted( void );
extern int fs_loadStack;
void FS_CopyFile( char *fromOSPath, char *toOSPath );
int FS_CreatePath( char *OSPath );
extern "C" size_t FS_FileRead( void *ptr, size_t size, size_t nitems, FILE *stream );
extern "C" size_t FS_FileWrite( const void *ptr, size_t size, size_t nmemb, FILE *stream );
extern "C" FILE *FS_FileOpen( const char *filename, const char *mode );
#if defined(NDEBUG) || defined(GFX_DLL)
extern "C" int FS_FileClose( FILE *stream );
#else
extern "C" void FS_FileClose( FILE *stream );
#endif
extern "C" int FS_FileSeek( FILE *file, int offset, int whence );
FILE *FS_FileForHandle( fileHandle_t f );
int FS_FilenameCompare( const char *s1, const char *s2 );
void FS_FullPath_f( void );
fileHandle_t FS_HandleForFile( FsThread streamThread );
char **FS_ListFilteredFiles( searchpath_t *searchPath, const char *path, const char *extension, const char *filter, FsListBehavior_e behavior, int *numfiles, int allocTrackType );
void FS_Path_f( void );
void FS_Remove( const char *osPath );
qboolean FS_FileExists( const char *file );
extern char fs_gamedir[];
void FS_SortFileList( char **filelist, int numfiles );
void FS_Startup( const char *gameName );
int FS_TouchFile( const char *name );
qboolean FS_UseSearchPath( const searchpath_t *pSearch );
int FS_filelength( fileHandle_t f );
int Sys_StreamedRead( void *buffer, int size, int count, fileHandle_t f );
int FS_GetModList( char *listbuf, int bufsize );
void FS_AddCommands( void );
#ifdef COD2SP
qboolean FS_Delete( const char *filename );
void FS_Rename( const char *wild, const char *s );
#else
void FS_SetRestrictions( void );
#endif
#if !defined(NDEBUG) && !defined(GFX_DLL)
char **Sys_ListFiles( const char *directory, const char *extension, const char *filter, int *numfiles, qboolean wantsubs );
void Sys_FreeFileList( char **list );
int I_stricmpwild( const char *wild, const char *s );
#endif
