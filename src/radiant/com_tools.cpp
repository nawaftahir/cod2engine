// original file name unknown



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
extern "C" void Engine_Stub() {} // original name unknown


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



extern "C" void Engine_Shutdown() // original name unknown
{
    FS_Shutdown(0);
    Dvar_Shutdown();
}
