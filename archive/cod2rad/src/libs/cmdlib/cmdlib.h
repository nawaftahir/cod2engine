#pragma once

void ConvertDOSToUnixName(char *dst, const char *src);
extern "C" void Error(const char *pFormat, ...);
void DefaultExtension(char *path, const char *extension);
extern "C" int LoadFile(const char *filename, void **bufferptr);
int LoadFileNoCrash(const char *filename, void **bufferptr);
extern "C" char *copystring(const char *s);
void InitFilesystem(const char *installDir, const char *game, const char *baseGame);
