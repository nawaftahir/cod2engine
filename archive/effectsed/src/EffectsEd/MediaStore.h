#pragma once

#include "GfxInterface.h"

bool Com_ValidXModelName(const char *name);
struct XModel *FX_XModelPrecache(const char *name);

const char *Media_GetName(unsigned int handle);
int Media_Register(const char *name, int type);

void Media_ClearNames();
