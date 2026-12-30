#pragma once

// savedevice.h: savegame files on disk.

#include "saveheader.h"

void WriteSaveToDeviceCleanup();
bool BuildCleanSavePath( char *cleanSavePath, int cleanSavePathSize, const char *filename, SaveType saveType );
qboolean WriteSaveToDevice( byte *data, int bufLength, const SaveHeader *saveHeader );
int ReadFromDevice( void *buffer, int bufLength, fileHandle_t fileHandle );
int OpenDevice( const char *name, fileHandle_t *fileHandle );
void CloseDevice( fileHandle_t fileHandle );
bool SaveExists( const char *savename );
