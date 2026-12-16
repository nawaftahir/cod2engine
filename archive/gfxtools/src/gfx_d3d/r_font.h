// Font records shared with backend drawing; storage and lookup stay in r_font.
#pragma once
#ifndef GFX_OC_TYPES
struct Material;
struct Glyph
{
    unsigned short letter;
    signed char x0, y0;
    unsigned char dx, pixelWidth, pixelHeight;
    float s0, t0, s1, t1;
};
struct Font_s
{
    const char *name;
    int pixelHeight, glyphCount;
    Material *material;
    Glyph *glyphs;
};
#endif
Glyph *R_GetCharacterGlyph(Font_s *font, unsigned int letter);

#ifdef GFX_TOOLS
unsigned char ColorIndex(unsigned char c);
Material *Material_Register(const char *name, int imageTrack);
Font_s *R_LoadFont(const char *name, int imageTrack);
Font_s *R_RegisterFont(const char *name, int imageTrack);
void R_DuplicateFont(Font_s *fontCopy, const char *name);
Glyph *R_GetCharacterGlyph(Font_s *font, unsigned int letter);
float R_NormalizedTextScale(Font_s *font, float scale);
int R_TextWidth(const char *text, int maxChars, Font_s *font);
int R_TextHeight(Font_s *font);
void R_AddCmdDrawTextWithCursor(const char *text, int maxChars, Font_s * font, float x, float y, float xScale, float yScale, const vec_t *color, int style, int cursorPos, char cursor);
void R_AddCmdDrawStretchPic(float x, float y, float w, float h,
    float s0, float t0, float s1, float t1, const float *color, Material *material);
void R_ShutdownFonts();
void R_DrawText(const char *text, int maxChars, Font_s * font, float x, float y, float xScale, float yScale, const vec_t *color, int style);
int R_ConsoleTextWidth(const short *string, int maxChars, Font_s *font);
void R_DrawConsoleText(const short *string, int maxChars, Font_s *font, float x,
    float y, float xScale, float yScale, const float *color, int style);
#endif
