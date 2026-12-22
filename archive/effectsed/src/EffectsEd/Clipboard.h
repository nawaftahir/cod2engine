#pragma once

int ClipBoard_SendDIB(const void *data, unsigned int size);
bool ClipBoard_GetDIB(void **data, unsigned int *size);
bool ScreenShot_Save(const char *filename, const char *ext, int width, int height);
