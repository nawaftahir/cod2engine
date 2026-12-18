#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include "../src/universal/q_shared.h"
#include "../src/universal/com_math.h"
#include "radassert.h"
#include "cmdline.h"

// not cod2rad.h: cmdlib.h declares the C Error, this file owns the C++ one
void Error(const char *fmt, ...);

struct Progress_t
{
	int startTime;
	int completed;
	int total;
	int nextTime;
	int lastTenths;
};

// file-static: its .bss section comes after UpdateProgress's flag, like retail
static Progress_t g_progress;

void Print(const char *fmt, ...)
{
	va_list argptr;

	va_start(argptr, fmt);
	vprintf(fmt, argptr);
	va_end(argptr);
}

// print hook for the shared engine files; identical code, so the linker folds it into Print (one copy at 0x413d30)
extern "C" void Com_Printf(const char *fmt, ...)
{
	va_list argptr;

	va_start(argptr, fmt);
	vprintf(fmt, argptr);
	va_end(argptr);
}

void Warning(int level, const char *fmt, ...)
{
	va_list argptr;

	if (level > options.warningLevel)
		return;

	va_start(argptr, fmt);
	vprintf(fmt, argptr);
	va_end(argptr);
}

__declspec(noreturn) void ErrorV(const char *fmt, va_list argptr)
{
	printf("\n");
	vprintf(fmt, argptr);
	if (fmt[strlen(fmt) - 1] != '\n')
		printf("\n");
	exit(-1);
}

void Error(const char *fmt, ...)
{
	va_list argptr;

	va_start(argptr, fmt);
	ErrorV(fmt, argptr);
}

void PrintDuration(int milliseconds)
{
	int hours;
	int minutes;
	int seconds;

	seconds = (milliseconds + 500) / 1000;
	hours = seconds / 3600;
	seconds -= hours * 3600;
	minutes = seconds / 60;
	seconds -= minutes * 60;

	if (hours)
		Print("%i:%02i:%02i", hours, minutes, seconds);
	else if (minutes)
		Print("%i:%02i", minutes, seconds);
	else
		Print("%i seconds", seconds);
}

static void UpdateProgress()
{
	static char s_assertDisable_UpdateProgress = 0;
	float percent;
	int tenths;
	int elapsed;

	if (options.quiet)
		return;

#line 105
	radAssert(g_progress.total, s_assertDisable_UpdateProgress);

	percent = g_progress.completed * 100.0f / g_progress.total;
	tenths = I_fround(percent * 10.0f);
	if (g_progress.lastTenths == tenths)
		return;

	g_progress.lastTenths = tenths;
	elapsed = timeGetTime() - g_progress.startTime;
	if (elapsed < g_progress.nextTime)
		return;

	g_progress.nextTime = elapsed + 500;
	Print("%i.%i%% complete", tenths / 10, tenths % 10);
	Print(", ");
	PrintDuration(elapsed);
	Print(" done, ");
	PrintDuration((int)((100.0f - percent) * (elapsed / percent)));
	Print(" remaining               ");
	Print("\r");
}

void StartProgress(const char *name)
{
	g_progress.completed = 0;
	g_progress.total = 1;
	g_progress.startTime = timeGetTime();
	g_progress.nextTime = 2000;
	g_progress.lastTenths = 0;
	Print("----------------------------------------\n%s\n", name);
	UpdateProgress();
}

void SetProgress(int completed, int total)
{
	g_progress.completed = completed;
	g_progress.total = total;
	UpdateProgress();
}

void AddProgress(int count)
{
	if (!g_progress.total)
		return;

	g_progress.completed += count;
	UpdateProgress();
}

void EndProgress()
{
	int elapsed;

	elapsed = timeGetTime() - g_progress.startTime;
	Print("Finished in ");
	PrintDuration(elapsed);
	Print(".                                                 \n");
	g_progress.completed = 0;
	g_progress.total = 0;
}
