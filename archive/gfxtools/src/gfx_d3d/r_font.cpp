#include "gfx.h"
#include "r_font.h"
#include <string.h>
int registeredFontCount = 0;
static Font_s *registeredFont[16];












Glyph *R_GetCharacterGlyph(Font_s *font, unsigned int letter)
{
    int top;
    int bottom;
    int mid;
    if (letter >= 0x20 && letter <= 0x7F)
    {
        assert( font->glyphs[letter - FONT_FIRST_MANDATORY_LETTER].letter == letter );
        return &font->glyphs[letter - 0x20];
    }
    top = font->glyphCount - 1;
    bottom = 0x60;
    while (bottom <= top)
    {
        mid = (top + bottom) / 2;
        if (font->glyphs[mid].letter == letter)
            return &font->glyphs[mid];
        if (font->glyphs[mid].letter < letter)
            bottom = mid + 1;
        else
            top = mid - 1;
    }
    return &font->glyphs[14];
}

















// Retail 1000bce0: this uses the same registry as font duplication.
Font_s *R_RegisterFont(const char *name, int imageTrack)
{
    assert( rg.registered );
    for (int index = 0; index < registeredFontCount; ++index)
        if (!I_stricmp(name, registeredFont[index]->name))
            return registeredFont[index];
    if (registeredFontCount >= 16)
    {
        R_Error(ERR_DROP, "R_RegisterFont: Too many fonts registered already.\n");
        return 0;
    }
    Font_s *font = R_LoadFont(name, imageTrack);
    if (!font)
        R_Error(ERR_DROP, "R_RegisterFont: Error while reading font '%s'", name);
    registeredFont[registeredFontCount] = font;
    ++registeredFontCount;
    return font;
}






















void R_DuplicateFont(Font_s *fontCopy, const char *name)
{
    int fontIndex;
    Font_s *font;
    const char *oldName;
    char *nameCopy;

    assert( rg.registered );
    for (fontIndex = 0; fontIndex < registeredFontCount; fontIndex++)
    {
        font = registeredFont[fontIndex];
        if (!I_stricmp(name, font->name))
        {
            oldName = font->name;
            *font = *fontCopy;
            font->name = oldName;
            return;
        }
    }
    if (registeredFontCount >= 16)
    {
        R_Error(ERR_DROP, "R_DuplicateFont: Too many fonts registered already.\n");
        return;
    }
    font = (Font_s *)ri.Hunk_AllocInternal(sizeof(Font_s));
    *font = *fontCopy;
    nameCopy = (char *)ri.Hunk_AllocInternal(strlen(name) + 1);
    strcpy(nameCopy, name);
    font->name = nameCopy;
    registeredFont[fontIndex] = font;
    registeredFontCount++;
}





// Mac name; Retail 1000bf20/1. Empty uncalled retail function.
void R_InitFonts()
{
    assert( registeredFontCount == 0 );
}

// Retail, in 10013080: keep stale entries; the count owns their visibility.
void R_ShutdownFonts()
{
    registeredFontCount = 0;
}




float R_NormalizedTextScale(Font_s *font, float scale)
{
    assert( font );
    assert( font->pixelHeight > 0 );
    return scale * 48.0f / font->pixelHeight;
}


int R_TextWidth(const char *text, int maxChars, Font_s *font)
{
    int maxWidth;
    int lineWidth;
    int count;
    unsigned int letter;
    Glyph *glyph;
    assert( text );
    assert( font );
    lineWidth = 0;
    maxWidth = 0;
    if (maxChars <= 0)
        maxChars = 0x7FFFFFFF;
    count = 0;
    while (*text && count < maxChars)
    {
        letter = ri.SEH_ReadCharFromString(&text, 0);
        if (letter == '\n')
        {
            lineWidth = 0;
            continue;
        }
        if (letter == '^' && text && *text != '^' && *text >= '0' && *text <= '9')
        {
            text++;
            continue;
        }
        glyph = R_GetCharacterGlyph(font, letter);
        lineWidth += glyph->dx;
        if (maxWidth < lineWidth)
            maxWidth = lineWidth;
        count++;
    }
    return maxWidth;
}







int R_TextHeight(Font_s *font)
{
    assert( font );
    return font->pixelHeight;
}

void R_DrawText(const char *text, int maxChars, FontHandle font, float x, float y, float xScale, float yScale, const vec_t *color, int style)
{
    R_AddCmdDrawTextWithCursor(text, maxChars, font, x, y, xScale, yScale, color, style, -1, 0);
}











// Retail 1000c0f0: the cap counts input entries, not expanded color bytes.
static const short *R_GetConsoleString(const short *string, int *limit, char *text,
    float *color, Bool *foundIcon)
{
    assert( string );
    assert( limit );
    assert( text );
    assert( foundIcon );
    if (*limit > 1023)
        *limit = 1023;
    int pos = 0;
    text[0] = 0;
    int currentColor = ColorIndex( ((unsigned char)'7') );
    int markedEnd = -1;
    *foundIcon = 0;
    int index = 0;
    const short *next = 0;
    for (; index < *limit; ++index)
    {
        unsigned short entry = (unsigned short)string[index];
        int infoValue = entry >> 8;
        if (infoValue != currentColor)
        {
            if (infoValue == 13 || infoValue == 16 || infoValue == 17 || infoValue == 18)
            {
                next = string + index;
                markedEnd = -1;
                *foundIcon = 1;
                break;
            }
            if (infoValue == 10)
            {
                if (color)
                    color[0] = (float)(entry & 255) * 0.003921568859368563f;
                continue;
            }
            if (infoValue == 11)
            {
                if (color)
                    color[1] = (float)(entry & 255) * 0.003921568859368563f;
                continue;
            }
            if (infoValue == 12)
            {
                if (color)
                    color[2] = (float)(entry & 255) * 0.003921568859368563f;
                continue;
            }




            assertInt( (infoValue >= ColorIndex( ((unsigned char)'0') )) && (infoValue <= ColorIndex( ((unsigned char)'9') )), infoValue );
            currentColor = infoValue;
            text[pos++] = '^';
            text[pos++] = (char)(currentColor + '0');
        }
        char ch = (char)string[index];
        text[pos] = ch;
        if (ch == ' ')
        {
            if (markedEnd == -1)
                markedEnd = pos;
        }
        else
            markedEnd = -1;
        ++pos;
    }

    assert( !*foundIcon );
    text[pos] = 0;
    if (markedEnd >= 0)
        text[markedEnd] = 0;
    *limit -= index;
    return next;
}






// Retail 1000c250: only a material entry consumes the icon and updates the limit.
static const short *R_GetConsoleIcon(const short *string, int *maxChars, float *iconWidth,
    float *iconHeight, Material **iconMaterial, float *color, Bool *horzFlip)
{
    assert( string );
    assert( maxChars );
    assert( iconWidth );
    assert( iconHeight );
    assert( iconMaterial );
    int infoValue = (unsigned short)string[0] >> 8;

    assert( (infoValue == HUDMSG_ICON_R) || (infoValue == HUDMSG_ICON_WIDTH) || (infoValue == HUDMSG_ICON_HEIGHT) || (infoValue == HUDMSG_ICON_MATERIAL) );
    *iconWidth = 1.0f;
    *iconHeight = 1.0f;
    *iconMaterial = 0;
    if (horzFlip)
        *horzFlip = 0;
    const short *text = string;
    for (int index = 0; index < *maxChars; ++index)
    {
        int value = text[index] & 255;
        switch ((unsigned short)text[index] >> 8)
        {
        case 13:
            if (color)
                color[0] = (float)value * 0.003921568859368563f;
            break;
        case 14:
            if (color)
                color[1] = (float)value * 0.003921568859368563f;
            break;
        case 15:
            if (color)
                color[2] = (float)value * 0.003921568859368563f;
            break;
        case 16:
            *iconWidth = (float)value * *iconWidth * 0.03125f;
            break;
        case 19:
            *iconWidth = (float)value * *iconWidth * 0.03125f;
            if (horzFlip)
                *horzFlip = 1;
            break;
        case 17:
            *iconHeight = (float)value * *iconHeight * 0.03125f;
            break;
        case 18:
        {
            ++index;
#ifndef GFX_TOOLS
            const char *name = ri.CL_GetHudMsgIconMaterialName(value);
            *iconMaterial = !name[0] ? rgp.defaultMaterial : Material_Register(name, 7);
#endif
            *maxChars -= index;
            return text + index;
        }
        default:





            assertFail( "Console icon info parsed without material being specified" );
            break;
        }
    }

    assertFail( "Console icon info parsed without material being specified" );
    return 0;
}

// Retail 1000c390: icon width is added in its original unscaled units.
int R_ConsoleTextWidth(const short *string, int maxChars, Font_s *font)
{
    float width = 0.0f;
    while (string)
    {
        char text[1024];
        Bool foundIcon;
        string = R_GetConsoleString(string, &maxChars, text, 0, &foundIcon);
        width += (float)R_TextWidth(text, maxChars, font);
        if (foundIcon)
        {
            float iconWidth, iconHeight;
            Material *material;
            string = R_GetConsoleIcon(string, &maxChars, &iconWidth, &iconHeight, &material, 0, 0);
            width += iconWidth;
        }
    }
    return (int)width;
}

// Name unconfirmed; Retail 1000c450/87. Inlined in R_DrawConsoleText, retail keeps the body.
static void R_DrawConsoleIcon(float x, float y, float w, float h, const float *color,
    Material *material, Bool horzFlip)
{
    if (horzFlip)
        R_AddCmdDrawStretchPic(x, y, w, h, 1.0f, 0.0f, 0.0f, 1.0f, color, material);
    else
        R_AddCmdDrawStretchPic(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color, material);
}

// Retail 1000c4b0: update the text offset only when an icon follows it.
void R_DrawConsoleText(const short *string, int maxChars, Font_s *font, float x,
    float y, float xScale, float yScale, const float *color, int style)
{
    float iconWidth;
    float iconHeight;
    float xOfs;
    float iconY;
    Material *iconMaterial;
    Bool iconWasFound;
    Bool iconHorzFlip;
    char convertedString[1024];
    float curColor[4];

    curColor[0] = color[0];
    curColor[1] = color[1];
    curColor[2] = color[2];
    curColor[3] = color[3];
    xOfs = 0.0f;
    while (string)
    {
        string = R_GetConsoleString(string, &maxChars, convertedString, curColor, &iconWasFound);
        if (convertedString[0])
        {
            R_DrawText(convertedString, 0x7fffffff, font, xOfs + x, y, xScale, yScale, curColor, style);
            if (iconWasFound)
                xOfs += (float)R_TextWidth(convertedString, maxChars, font) * xScale;
        }
        if (iconWasFound)
        {
            string = R_GetConsoleIcon(string, &maxChars, &iconWidth, &iconHeight,
                &iconMaterial, curColor, &iconHorzFlip);
            iconWidth = iconWidth * (float)font->pixelHeight * xScale;
            iconHeight = iconHeight * (float)font->pixelHeight * yScale;
            iconY = y - ((float)font->pixelHeight * yScale * 0.8f + iconHeight) * 0.5f;
            R_DrawConsoleIcon(xOfs + x, iconY, iconWidth, iconHeight, curColor, iconMaterial, iconHorzFlip);
            xOfs += iconWidth;
        }
    }
}
