// TU name unknown: retail places this between poly2d and print (0x413a80)
#include "mapio.h"
#include "cmdline.h"
#include "geometry.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

extern "C" char *GetPolyFileExtension();
void StripExtension(char *path);

void LoadPolyFile(const char *mapName)
{
	vec3_t xyz[16];
	vec2_t st[16];
#ifdef _WIN64
	char filename[64];
#else
	char filename[256];
#endif
	char line[1024];
	char token[1024];
	MskMaterial_t *mskMtl;
	FILE *f;
	int size;
	int count;
	int i;

	strcpy(filename, mapName);
	StripExtension(filename);
	strcat(filename, GetPolyFileExtension());
	f = fopen(filename, "r");
	if (!f)
		return;
	while (fgets(line, sizeof(line), f))
	{
		size = strlen(line);
		while (isspace(line[size - 1]))
			size--;
		line[size] = 0;
		if (!fgets(token, sizeof(token), f))
			Error("Unexpected end of file in %s\n", filename);
		count = atoi(token);
		for (i = 0; i < count; i++)
		{
			if (!fgets(token, sizeof(token), f))
				Error("Unexpected end of file in %s\n", filename);
			if (sscanf(token, "( %g %g %g %g %g )\n", &xyz[i][0], &xyz[i][1], &xyz[i][2], &st[i][0], &st[i][1]) != 5)
				Error("File %s has been corrupted\n", filename);
		}
		mskMtl = LoadMaterial(line);
		for (i = 2; i < count; i++)
			Geo_AddTriangle(mskMtl, xyz[0], xyz[1], xyz[i], st[0], st[1], st[i]);
	}
	fclose(f);
}
