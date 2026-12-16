// Font file loading.
#include "gfx.h"
#include <string.h>

Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack);

// Retail 1000c6a0: the disk header omits the runtime glyph pointer.
struct FontFileHeader
{
	unsigned int nameOffset;
	int pixelHeight, glyphCount;
	unsigned int materialOffset;
};

Font_s *R_LoadFont(const char *name, int imageTrack)
{
	fileHandle_t file;
	int length;
	Font_s *font;

	length = FS_FOpenFileRead(name, &file, 1);
	if (length < 0)
	{
		if (length == -2)
			Com_Printf("^1ERROR: Couldn't find font in iwd files or localized directories '%s'\n", name);
		else
			Com_Printf("^1ERROR: Couldn't find font '%s'\n", name);
		return 0;
	}
	if (length < sizeof(FontFileHeader))
	{
		FS_FCloseFile(file);
		Com_Printf("^1ERROR: Font file '%s' too small\n", name);
		return 0;
	}
	font = (Font_s *)Hunk_AllocInternal(length + sizeof(Font_s) - sizeof(FontFileHeader));
	FS_Read(font, sizeof(FontFileHeader), file);
	FS_Read(font + 1, length - sizeof(FontFileHeader), file);
	FS_FCloseFile(file);
	const char *strings = (const char *)&font->pixelHeight;
	font->glyphs = (Glyph *)(font + 1);
	font->name += (int)strings;
	const char *materialName = strings + (int)font->material;
	font->material = Material_RegisterHandle(materialName, 0, imageTrack);
	return font;
}
