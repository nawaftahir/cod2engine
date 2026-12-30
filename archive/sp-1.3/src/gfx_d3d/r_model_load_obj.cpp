// Model skin loading.
#include "gfx.h"


Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack);
void *Model_Alloc(int size);

#define MAX_QPATH 64
char *strlwr(char *string);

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

int marker_r_model_load_obj;
