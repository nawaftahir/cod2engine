/*
mapfile.cpp: map file parsing shared by the tools
*/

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

/*
================
ParseFlagTokens

Parses "contents" or "toolFlags" from brush. Reads keyword token, if it
matches then reads flag names until ";" and returns OR'd flags.
================
*/
int ParseFlagTokens(const char **parsePtr, const char *keyword, const ContentFlag_t *flagTable)
{
  char *token;
  int tableIdx;
  int flags;

  token = Com_Parse(parsePtr);

  if ( strcmp(token, keyword) )
  {
    /* token wasn't the expected keyword, push it back */
    Com_UngetToken();
    return 0;
  }

  /* accumulate flags until semicolon terminator */
  flags = 0;
  while (1)
  {
    token = Com_ParseOnLine(parsePtr);
    if ( !*token )
      Error("missing token for '%s'", keyword);
    if ( *token == ';' )
      break;

    /* look up flag name in table */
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

/*
================
ParseContentsFlags

Parses "contents" keyword from map file and returns content flags.
================
*/
int ParseContentsFlags(const char **parsePtr)
{
  return ParseFlagTokens(parsePtr, "contents", contentsTable);
}

/*
================
ParseToolFlags

Parses "toolFlags" keyword from map file and returns tool flags.
================
*/
int ParseToolFlags(const char **parsePtr)
{
  return ParseFlagTokens(parsePtr, "toolFlags", toolFlagsTable);
}

/*
================
Map_BeginParseSession
================
*/
void Map_BeginParseSession(char *mapFilePath)
{
  Com_BeginParseSession(mapFilePath);
  Com_SetSpaceDelimited(0);
  Com_SetParseNegativeNumbers(1);
}

/*
================
Map_EndParseSession
================
*/
void Map_EndParseSession(void)
{
  Com_EndParseSession();
}
