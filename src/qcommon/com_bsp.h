#pragma once

void *Com_GetBsp(int *size, int *checksum);
void Com_LoadBsp(const char *filename);
void Com_UnloadBsp();
