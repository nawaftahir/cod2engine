#pragma once

#if defined( COD2SP ) || defined( GFX_TOOLS )
#define GFX_MAX_CLIENT_VIEWS 1
#else
#define GFX_MAX_CLIENT_VIEWS 4
#endif

#define GFX_MAX_SCENE_ENTITIES 2046
#define GFX_MAX_ENTITIES (GFX_MAX_CLIENT_VIEWS * GFX_MAX_SCENE_ENTITIES)
#ifdef GFX_TOOLS
#define GFX_CMD_BUFFER_SIZE 0x1800000
#define MAX_MATERIALS 4096
#else
#define GFX_CMD_BUFFER_SIZE (GFX_MAX_CLIENT_VIEWS * 49152)
#define MAX_MATERIALS 1024
#endif

union GfxColor
{
    unsigned int packed;
    unsigned char array[4];
};
