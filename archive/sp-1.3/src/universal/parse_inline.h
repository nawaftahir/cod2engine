#pragma once
#include <stddef.h>

#ifdef _MSC_VER
typedef char parse_token_offset[(offsetof(ParseThreadInfo, tokenPos) == 0x45c4) ? 1 : -1];
typedef char parse_previous_token_offset[(offsetof(ParseThreadInfo, prevTokenPos) == 0x45c8) ? 1 : -1];
#endif

ParseThreadInfo *Com_GetParseThreadInfo();
void Com_ScriptErrorDrop(const char *message, ...);

// Defined in q_parse.cpp
extern "C" void Com_UngetToken();
char *Com_ParseExt(const char **text, int allowLineBreaks);
char *Com_Parse(const char **data_p);
