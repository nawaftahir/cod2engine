// Texture records the shader code reads; included before the backend helpers so the file keeps its function order.
#pragma once
struct water_t
{
    byte beforeImage[0x40];
    GfxImage *image;
};
struct MaterialWaterDef
{
    byte beforeMap[0x1c];
    water_t *map;
};
struct MaterialTextureDef
{
    const char *name;
    byte samplerState, semantic, unused[2];
    union { GfxImage *image; MaterialWaterDef *water; } u;
};

// Name unconfirmed.
inline GfxImage *RB_GetTextureImage(const MaterialTextureDef *texture)
{
	return texture->u.image;
}
