// retail links this after zlib, original file name unknown
#include "../src/universal/q_shared.h"
#include "../src/universal/dvar.h"
#include "../src/universal/com_files.h"

int UNNAMED_14bd5800[2]; // not referenced in retail, original name unknown; the owning file is a guess (the last one linked)

// installDir -> fs_basepath, baseGame -> fs_basegame, game -> fs_game
extern "C" void InitFilesystem(const char *installDir, const char *game, const char *baseGame)
{
	Swap_Init();
	Dvar_Init();
	if (installDir)
		Dvar_SetStringByName("fs_basepath", installDir);
	if (baseGame)
		Dvar_SetStringByName("fs_basegame", baseGame);
	if (game)
		Dvar_SetStringByName("fs_game", game);
	FS_InitFilesystem();
}

void ShutdownFilesystem(void)
{
	FS_Shutdown(1);
	Dvar_Shutdown();
}
