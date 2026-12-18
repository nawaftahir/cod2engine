#pragma once
#include "lighting.h"

// retail 0x4100a0: allocates the bleed masks, marks them from the geometry, then fixes every lightmap
void FUN_004100a0(int lmapCount, int threads);
