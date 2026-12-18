// retail cod2rad/cod2rad.cpp (cod4rad keeps the same file): Com_Error, Sys_IsMainThread, main
#include "cod2rad.h"
#include "cmdline.h"
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include "../src/qcommon/qcommon.h"

extern void ErrorV(const char *fmt, va_list args);
extern void SetErrorHandler(void (*handler)(const char *fmt, va_list args));
extern void SL_Restart();
extern bool LoadMapFile(char *mapName);
extern int WriteMapFile(const char *mapName);
extern void RunLightCompile(int threadCount);

extern "C" void Com_Error(errorParm_t code, const char *fmt, ...)
{
	char buf[0x10000];
	va_list argptr;

	va_start(argptr, fmt);
	_vsnprintf(buf, sizeof(buf), fmt, argptr);
	va_end(argptr);
	Error("%s", buf);
}

// the light compiler runs its own threads; engine asserts only ask about the main one
bool Sys_IsMainThread()
{
	return true;
}

int main(int argc, const char **argv)
{
	DWORD startTime;
	int elapsed;
	int hours;
	int minutes;
	int seconds;

	startTime = timeGetTime();
	SetErrorHandler(ErrorV);
	if (ParseCommandLine(argc, argv))
	{
		SL_Restart();
		if (LoadMapFile(options.mapName))
		{
			RunLightCompile(options.threadCount);
			WriteMapFile(options.mapName);
			elapsed = (timeGetTime() - startTime + 500) / 1000;
			hours = elapsed / 3600;
			minutes = elapsed % 3600 / 60;
			seconds = elapsed % 60;
			printf("\nEntire light compile finished in ");
			if (hours)
				printf("%i hours ", hours);
			if (minutes)
				printf("%i minutes ", minutes);
			printf("%i seconds\n", seconds);
		}
	}
	return 0;
}
