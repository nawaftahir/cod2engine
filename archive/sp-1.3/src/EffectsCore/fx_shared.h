#pragma once

// Declarations the effects files share with the engine headers of this tree.
#ifndef ALIGNED
#define ALIGNED(x) __declspec(align(x))
#endif

extern "C" char *va( const char *format, ... );

struct XModel;
struct Material;

#if defined(_WIN32) && !defined(strcasecmp)
#define strcasecmp stricmp
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
