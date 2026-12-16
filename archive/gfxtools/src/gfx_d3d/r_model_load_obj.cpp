// Model skin loading. TU name from the Mac 1.3 build path.
#include "gfx.h"


Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack);
void *Model_Alloc(int size);

#define MAX_QPATH 64
char *strlwr(char *string);




// Retail 10020400/278: API59 slot97; Mac 1.3 calls this R_LoadXSkins.
Material ***R_LoadXSkins(const XModel *model)
{
	char materialName[64];
	XSurface **surfaces;
	int *partBits;
	int numLods;
	int lod;
	int surfCount;
	int surfIndex;
	Material ***skins;
	Material **next;

	numLods = XModelGetNumLods(model);
	surfCount = 0;
	for (lod = 0; lod < numLods; ++lod)
		surfCount += XModelGetSurfaces(model, &surfaces, lod, &partBits);
	skins = (Material ***)Model_Alloc((surfCount + numLods) * sizeof(void *));
	next = (Material **)(skins + numLods);
	for (lod = 0; lod < numLods; ++lod)
	{
		surfCount = XModelGetSurfaces(model, &surfaces, lod, &partBits);
		skins[lod] = next;
		next += surfCount;
		for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
		{
			strcpy(materialName, XModelGetSurfaceName(model, surfIndex, lod));
			assert( strlen( materialName ) < MAX_QPATH );
			strlwr(materialName);
			skins[lod][surfIndex] = Material_RegisterHandle(materialName, 0, 8);
		}
	}
	return skins;
}
