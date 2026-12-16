// Light definition file loading.
#include "r_local.h"
#include "r_light.h"

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
char *I_strlwr(char *text);

// Retail 10015090/68: packed sampler byte and a NUL-terminated image name.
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











































// Retail 100150e0/172: an empty file is freed, a negative read is not.
GfxLightDef *R_LoadLightDef(const char *name)
{
    void *buffer;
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
