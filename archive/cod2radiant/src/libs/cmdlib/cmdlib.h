#pragma once

void ConvertDOSToUnixName(char *dst, const char *src);
extern "C" void Error(const char *pFormat, ...);
void DefaultExtension(char *path, const char *extension);
int LoadFile(const char *filename, void **bufferptr);
int LoadFileNoCrash(const char *filename, void **bufferptr);
