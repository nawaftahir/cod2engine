#ifndef COD2_MSVC_STRINGS_H
#define COD2_MSVC_STRINGS_H
#ifdef _WIN32
#include <string.h>
#define strcasecmp  strcmpi
#define strncasecmp strnicmp
#endif
#endif
