#ifdef COD2RAD
#include "r_rad_local.h"
#include "../universal/q_header_static.h"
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
#else
#include "r_local.h"
#include "r_light.h"

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
extern "C" char *I_strlwr(char *text);

static const byte *R_LoadLightImage(const byte *data, GfxLightImage *image)
{
    image->samplerState = *data++;
    int length = strlen((const char *)data);
    if (length)
        image->image = Image_Register((const char *)data, 1, 5);
    else
        image->image = 0;
    return data + length + 1;
}

GfxLightDef *R_LoadLightDef(const char *name)
{
    void *buffer;
#line 66
    assert( name );
    const char *filename = va("lights/%s", name);
    int length = FS_ReadFile(filename, &buffer);
    if (length < 0)
        return 0;
    if (!length)
    {
        FS_FreeFile(buffer);
        return 0;
    }
    GfxLightDef *definition = (GfxLightDef *)Hunk_AllocInternal(sizeof(GfxLightDef));
    definition->name = (char *)Hunk_AllocInternal(strlen(name) + 1);
    const byte *data = (const byte *)buffer;
    definition->type = *data++;
    data = R_LoadLightImage(data, &definition->cookie);
    R_LoadLightImage(data, &definition->attenuation);
    strcpy((char *)definition->name, name);
    I_strlwr((char *)definition->name);
    FS_FreeFile(buffer);
    return definition;
}

int marker_r_light_load_obj;
#endif
