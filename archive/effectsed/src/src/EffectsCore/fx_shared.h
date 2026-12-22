#pragma once

// Declarations the effects files share with the engine headers of this tree.
#define ALIGNED(x) __declspec(align(x))

char *va( const char *format, ... );

struct XModel;
struct Material;

#define strcasecmp stricmp

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
