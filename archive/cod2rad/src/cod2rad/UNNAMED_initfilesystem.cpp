// File name unknown: the 64-bit exe has this function last, after r_xsurface.
#include <stdio.h>
#include "../src/universal/q_shared.h"
#include "../src/universal/dvar.h"
#include "../src/universal/com_files.h"

// installDir -> fs_basepath, baseGame -> fs_basegame, game -> fs_game
void InitFilesystem(const char *installDir, const char *game, const char *baseGame)
{
	Swap_Init();
	Dvar_Init();
	if (installDir)
		Dvar_SetFromStringByName("fs_basepath", installDir);
	if (baseGame)
		Dvar_SetFromStringByName("fs_basegame", baseGame);
	if (game)
		Dvar_SetFromStringByName("fs_game", game);
	FS_InitFilesystem();
}
