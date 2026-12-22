// Com_Error; real file name unknown.
#include "stdafx.h"
#include "EffectsEdShared.h"
#include <stdarg.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

extern "C" void Com_Error(int code, const char *fmt, ...)
{
	char msg[0x10000];
	va_list argptr;

	va_start(argptr, fmt);
	_vsnprintf(msg, sizeof(msg), fmt, argptr);
	va_end(argptr);

	const char *out = msg;
	if (msg[0] && !isalnum(msg[0]))
		out = msg + 1;
	ErrorBox(out);
	if (code == 0 || code == 1)
		exit(0);
}
