// Light definition file loading (lights/<name>): type byte, then two sampler-byte + image-name records.
#include "r_rad_local.h"
#include "../universal/q_header_static.h"
// image record: skips the sampler byte, loads the named image or clears it
static const byte *R_LoadLightImage(const byte *data, GfxRawImage *image)
{
	const byte *name = data + 1;
	int length = strlen((const char *)name);
	if (length)
		Image_GetRawPixels((const char *)name, image);
	else
		memset(image, 0, sizeof(GfxRawImage));
	return name + (length + 1);
}

bool R_LoadLightDef(const char *name, int *type, GfxRawImage *attenuation, GfxRawImage *cookie)
{
	void *buffer;

#line 106
	assert( name );
	const char *filename = va("lights/%s", name);
	int length = FS_ReadFile(filename, &buffer);
	if (length < 0)
		return false;
	if (!length)
	{
		FS_FreeFile(buffer);
		return false;
	}
	const byte *data = (const byte *)buffer;
	*type = *data;
	data = R_LoadLightImage(data + 1, cookie);
	R_LoadLightImage(data, attenuation);
	FS_FreeFile(buffer);
	return true;
}
