// Flag lists of the .map brush format: write and parse "contents" and "toolFlags".
// ParseFlagTokens follows cod2map map.c ParseFlagTokens.
#include "stdafx.h"
#include "mapparsing.h"
#include <string.h>
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/q_shared.h"




// retail .rdata 0x53d944 and 0x53d964
const ContentFlag_t contentFlagNames[] = { { "weaponClip", 0x8002080 }, { "nonColliding", 0x8000004 }, { "detail", 0x8000000 }, { NULL, 0 } };
const ContentFlag_t toolFlagNames[] = { { "splitGeo", 0x100 }, { NULL, 0 } };








// writes "  key flag flag ...;" for the set bits of flags
void MapLoad_ParseBrush_Content(const char *key, const ContentFlag_t *table, AbstractFileWrapper *f, int flags)
{
    if (flags)
    {
        f->Printf("  %s", key);
        for (int i = 0; table[i].name; i++)
        {
            if ((table[i].flags & flags) == table[i].flags)
            {
                f->Printf(" %s", table[i].name);
                flags &= ~table[i].flags;
            }
        }
        f->Printf(";\n");
    }
}

// reads "keyword flag flag ...;" and returns the OR of the flags, 0 when keyword is not next
int ParseFlags(const char **parsePtr, const char *keyword, const ContentFlag_t *table)
{
    char *token = Com_Parse(parsePtr);
    if (strcmp(token, keyword))
    {
        Com_UngetToken();
        return 0;
    }
    int flags = 0;
    while (1)
    {
        token = Com_ParseOnLine(parsePtr);
        if (!*token)
            Error("missing token for '%s'", keyword);
        if (*token == ';')
            break;
        int i = 0;
        while (1)
        {
            if (!table[i].name)
                Error("'%s' is not a known token for '%s'", token, keyword);
            if (!strcmp(token, table[i].name))
                break;
            i++;
        }
        flags |= table[i].flags;
    }
    return flags;
}

void WriteContents(AbstractFileWrapper *f, int flags)
{
    MapLoad_ParseBrush_Content("contents", contentFlagNames, f, flags);
}

void WriteToolFlags(AbstractFileWrapper *f, int flags)
{
    MapLoad_ParseBrush_Content("toolFlags", toolFlagNames, f, flags);
}

int ParseContents(const char **parsePtr)
{
    return ParseFlags(parsePtr, "contents", contentFlagNames);
}

int ParseToolFlags(const char **parsePtr)
{
    return ParseFlags(parsePtr, "toolFlags", toolFlagNames);
}


// no callers in retail; the q_parse setters are inlined across files
void BeginMapParse(const char *filename)
{
    Com_BeginParseSession(filename);
    Com_SetSpaceDelimited(0);
    Com_SetParseNegativeNumbers(1);
}

void EndMapParse()
{
    Com_EndParseSession();
}
