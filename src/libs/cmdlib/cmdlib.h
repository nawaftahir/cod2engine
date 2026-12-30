#pragma once
#include <stdio.h>
#include <stdarg.h>

#ifdef COD2MAP
#define CMDLIB_C extern "C"
#else
#define CMDLIB_C extern
#endif

#if defined(COD2MAP) || defined(COD2RAD)
#define CMDLIB_FILE_C extern "C"
#else
#define CMDLIB_FILE_C extern
#endif

typedef void (*PFN_ERR)(const char *pFormat, va_list argptr);
typedef void (*PFN_PRINTF)(const char *pFormat, va_list argptr);
typedef void (*PFN_ERR_NUM)(int nErr, const char *pFormat, va_list argptr);
typedef void (*PFN_PRINTF_NUM)(int nErr, const char *pFormat, va_list argptr);

extern "C" void Error(const char *pFormat, ...);
void Printf(const char *pFormat, ...);
void ErrorNum(int nErr, const char *pFormat, ...);
void PrintfNum(int nErr, const char *pFormat, ...);
CMDLIB_C void SetErrorHandler(PFN_ERR pe);
void SetPrintfHandler(PFN_PRINTF pe);
void SetErrorHandlerNum(PFN_ERR_NUM pe);
void SetPrintfHandler(PFN_PRINTF_NUM pe);
void *qmalloc(size_t nSize);
CMDLIB_C int Q_filelength(FILE *f);
FILE *SafeOpenWrite(const char *filename);
CMDLIB_FILE_C FILE *SafeOpenRead(const char *filename);
CMDLIB_FILE_C void SafeRead(FILE *f, void *buffer, int count);
CMDLIB_FILE_C void SafeWrite(FILE *f, const void *buffer, int count);
CMDLIB_FILE_C int LoadFile(const char *filename, void **bufferptr);
int LoadFileNoCrash(const char *filename, void **bufferptr);
void SaveFile(const char *filename, void *buffer, int count);
CMDLIB_C void DefaultExtension(char *path, const char *extension);
void DefaultPath(char *path, char *basepath);
void StripFilename(char *path);
CMDLIB_C void StripExtension(char *path);
void ExtractFilePath(const char *path, char *dest);
CMDLIB_C void ExtractFileName(const char *path, char *dest);
void ExtractFileBase(const char *path, char *dest);
void ExtractFileExtension(const char *path, char *dest);
void ConvertDOSToUnixName(char *dst, const char *src);
char *StrDup(char *pStr);
char *StrDup(const char *pStr);
CMDLIB_C void qprintf(const char *format, ...);
CMDLIB_C void _printf(const char *format, ...);
const char *FindPrevDirComponent(const char *path, const char *pos);
CMDLIB_C void CreatePathFromMaps(const char *path);
CMDLIB_C void ReplacePathComponent(char *path, const char *oldName, const char *newName);
CMDLIB_C char *ExpandArg(const char *path);
CMDLIB_C char *ExpandPath(const char *path);
CMDLIB_C char *ExpandGamePath(const char *path);
CMDLIB_FILE_C char *copystring(const char *s);
CMDLIB_C double I_FloatTime(void);
CMDLIB_C void Q_getwd(char *out);

#ifdef COD2RAD
void InitFilesystem(const char *installDir, const char *game, const char *baseGame);
#endif
#ifdef COD2MAP
extern "C" void InitFilesystem(const char *installDir, const char *game, const char *baseGame);
#endif

#ifdef COD2MAP
extern "C" char qdir[1024];
#else
extern char qdir[1024];
#endif
