/*
 * Starts and stops the engine code the editor shares with the game.
 * The original file name is unknown.
 */



#include <stdarg.h>
#include <stdio.h>
#include "../src/universal/com_files.h"
#include "../src/universal/dvar.h"
#include "../src/universal/q_shared.h"
extern "C" void Com_Printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}
extern "C" void Engine_Stub() {}


void Engine_Init(const char *basepath, const char *game, const char *basegame)
{
    Swap_Init();
    Dvar_Init();
    if (basepath)
        Dvar_SetStringByName("fs_basepath", basepath);
    if (basegame)
        Dvar_SetStringByName("fs_basegame", basegame);
    if (game)
        Dvar_SetStringByName("fs_game", game);
    FS_InitFilesystem();
}


// Retail 0x00408fd0
extern "C" void Engine_Shutdown()
{
    FS_Shutdown(0);
    Dvar_Shutdown();
}
