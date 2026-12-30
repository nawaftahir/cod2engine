// Sizes that depend on how many split-screen views the build holds: 4 in multiplayer, 1 in singleplayer.
#pragma once

#define GFX_MAX_VIEWS 1

#define GFX_MAX_SCENE_ENTITIES 2046
#define GFX_MAX_ENTITIES (GFX_MAX_VIEWS * GFX_MAX_SCENE_ENTITIES)
#define GFX_CMD_BUFFER_SIZE (GFX_MAX_VIEWS * 49152)

// AFTER_ENTITIES is for fields behind entities[], AFTER_COMMANDS for fields behind commands.
#define AFTER_ENTITIES(ofs) ((ofs) - (4 - GFX_MAX_VIEWS) * GFX_MAX_SCENE_ENTITIES * 116)
#define AFTER_COMMANDS(ofs) (AFTER_ENTITIES(ofs) - (4 - GFX_MAX_VIEWS) * 49152)
