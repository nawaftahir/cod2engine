#pragma once

void *Com_GetBspHeader(int *size, int *checksum);
void Com_LoadBsp(const char *filename);
void Com_UnloadBsp();
