#pragma once

void ConvertDOSToUnixName(char *dst, const char *src);
EXTERN_C void Error(const char *pFormat, ...);
EXTERN_C void DefaultExtension(char *path, char *extension);
EXTERN_C int LoadFile(const char *filename, void **bufferptr);
int LoadFileNoCrash(const char *filename, void **bufferptr);
EXTERN_C char *copystring(const char *s);
EXTERN_C void InitFilesystem(const char *installDir, const char *game, const char *baseGame);
