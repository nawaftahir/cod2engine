#include "stdafx.h"
#include "../src/universal/com_files.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/assertive.h"

#include "EffectsEdShared.h"
#include "generic_stuff.h"

static char *s_materialNames[0x2000];
static volatile int s_materialCount = 0;
static int s_materialIndex = 0;

const char *Material_GetNextName() // original name unknown
{
	if (s_materialIndex < s_materialCount)
		return s_materialNames[s_materialIndex++];
	return NULL;
}

void Material_FreeNames() // original name unknown
{
	for (int i = 0; i != s_materialCount; i++)
		FreeString(s_materialNames[i]);
	s_materialCount = 0;
	s_materialIndex = 0;
}

static void Material_AddName(const char *name) // original name unknown
{
	if (s_materialCount < 0x2000)
	{
		s_materialNames[s_materialCount] = CopyString(name);
		strcpy(s_materialNames[s_materialCount], name);
		s_materialCount++;
	}
}

static const char s_materialsDir[] = "/materials";

void Material_FindNames(const char *dir, const char *extension) // original name unknown
{
	char subdir[64];
	char path[64];
	int count;
	char **list;
	int i;

	if (s_materialCount >= 0x2000)
		return;
	Com_sprintf(path, sizeof(path), "%s/%s", s_materialsDir, dir);
	list = FS_ListFiles(path, "/", FS_LIST_ALL, &count, 10);
	for (i = 0; i < count; i++)
	{
		if (list[i][0] && list[i][0] != '.' && strcmp(list[i], "techniques"))
		{
			Com_sprintf(subdir, sizeof(subdir), "%s/%s", dir, list[i]);
			Material_FindNames(subdir, extension);
		}
	}
	FS_FreeFileList(list, 10);
	if (s_materialCount >= 0x2000)
		return;
	list = FS_ListFiles(path, extension, FS_LIST_ALL, &count, 10);
	for (i = 0; i < count; i++)
	{
		if (!strchr(list[i], '.'))
			Material_AddName(va("%s/%s", dir, list[i]));
	}
	FS_FreeFileList(list, 10);
}

void Material_LoadNames() // original name unknown
{
#line 110
	assert(g_bGamedirValid);
	if (!s_materialCount && g_bGamedirValid)
	{
		Material_FindNames("", "");
		if (!s_materialCount)
		{
			WarningBox("WARNING: no material files found\n");
			Material_AddName("NO MATERIALS FOUND");
		}
	}
}

void Material_RewindNames() // original name unknown
{
	Material_LoadNames();
	s_materialIndex = 0;
}
