#include "cod2map.h"

static const ContentFlag_t contentsTable[] = {
    { "weaponClip",    CONTENTS_DETAIL | CONTENTS_CLIPSHOT | CONTENTS_MISSILECLIP },
    { "nonColliding",  CONTENTS_DETAIL | CONTENTS_NONCOLLIDING },
    { "detail",        CONTENTS_DETAIL },
    { NULL, 0 }
};

static const ContentFlag_t toolFlagsTable[] = {
    { "splitGeo",  0x00000100 },
    { NULL, 0 }
};

int ParseFlagTokens(const char **parsePtr, const char *keyword, const ContentFlag_t *flagTable) // original name unknown
{
  char *token;
  int tableIdx;
  int flags;

  token = Com_Parse(parsePtr);

  if ( strcmp(token, keyword) )
  {
    Com_UngetToken();
    return 0;
  }

  flags = 0;
  while (1)
  {
    token = Com_ParseOnLine(parsePtr);
    if ( !*token )
      Error("missing token for '%s'", keyword);
    if ( *token == ';' )
      break;

    for ( tableIdx = 0; ; ++tableIdx )
    {
      if ( !flagTable[tableIdx].name )
        Error("'%s' is not a known token for '%s'", token, keyword);
      if ( !strcmp(token, flagTable[tableIdx].name) )
      {
        flags |= flagTable[tableIdx].flags;
        break;
      }
    }
  }
  return flags;
}

int ParseContentsFlags(const char **parsePtr) // original name unknown
{
  return ParseFlagTokens(parsePtr, "contents", contentsTable);
}

int ParseToolFlags(const char **parsePtr) // original name unknown
{
  return ParseFlagTokens(parsePtr, "toolFlags", toolFlagsTable);
}

void Map_BeginParseSession(char *mapFilePath) // original name unknown
{
  Com_BeginParseSession(mapFilePath);
  Com_SetSpaceDelimited(0);
  Com_SetParseNegativeNumbers(1);
}

void Map_EndParseSession(void) // original name unknown
{
  Com_EndParseSession();
}
