// Starts and stops the engine code the editor shares with the game. The real file name is not known.
#include "../src/universal/com_files.h"
#include "../src/universal/dvar.h"
#include "../src/universal/q_shared.h"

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

extern "C" void Engine_Shutdown()
{
	FS_Shutdown(1);
	Dvar_Shutdown();
}
