#pragma once
#include <stddef.h>

#ifdef _MSC_VER
// Retail 1005f3f0: store tokenPos at45c4 from prevTokenPos at45c8.
typedef char parse_token_offset[(offsetof(ParseThreadInfo, tokenPos) == 0x45c4) ? 1 : -1];
typedef char parse_previous_token_offset[(offsetof(ParseThreadInfo, prevTokenPos) == 0x45c8) ? 1 : -1];
#endif

ParseThreadInfo *Com_GetParseThreadInfo();
void Com_ScriptErrorDrop(const char *message, ...);

// Defined in q_parse.cpp; LTCG inlines them per call site.
void Com_UngetToken();
char *Com_ParseExt(const char **text, int allowLineBreaks);
char *Com_Parse(const char **data_p);
