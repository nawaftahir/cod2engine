#include "stdafx.h"
#include <string>
#include "../src/universal/assertive.h"
#include "EffectsEdShared.h"
#include "generic_stuff.h"

#include "../src/universal/com_files.h"
#include "com_tools.h"
#include "../src/universal/dvar.h"

std::string g_lastErrorText;
bool g_bGamedirValid;

static bool s_bNoErrorBoxes = false;


void NormalizePath(char *path) // original name unknown
{
	strlwr(path);
	for (char *p = path; *p; p++)
	{
		if (*p == '\\')
			*p = '/';
	}
}

bool MakeGameRelativePath(const char *fullPath, char *relPath) // original name unknown
{
	char path[1024];
	strcpy(path, fullPath);
	_strlwr(path);
	for (char *p = path; *p; p++)
	{
		if (*p == '\\')
			*p = '/';
	}

	int len = strlen(AppVars.gamePath);
	if (strncmp(path, AppVars.gamePath, strlen(AppVars.gamePath) - 1))
		return false;
	char *pathIter = &path[len];
	if (*pathIter != '/')
		return false;

	for (pathIter++; *pathIter; pathIter++)
	{
		if (*pathIter == '/')
			break;
	}
#line 68
	assert(*pathIter);
	strcpy(relPath, pathIter);
	return true;
}

void SetGamePath(const char *gamePath) // original name unknown
{
	if (g_bGamedirValid)
	{
		FS_Shutdown(1);
		g_bGamedirValid = false;
	}

	if (gamePath && *gamePath)
	{
		char path[1024];
		strcpy(path, gamePath);
		NormalizePath(path);
		strcpy(AppVars.gamePath, path);
		Engine_Init(AppVars.gamePath, "", "");
		Dvar_SetStringByName("fs_homepath", AppVars.gamePath);
		if (FS_Initialized() && FS_DefaultConfigExists())
			g_bGamedirValid = true;
	}
}

char *va(char *format, ...)
{
	va_list argptr;
	static char string[16][1024];
	static int index = 0;

	index = (index + 1) & 15;
	va_start(argptr, format);
	_vsnprintf(string[index], sizeof(string[0]), format, argptr);
	va_end(argptr);
	string[index][sizeof(string[0]) - 1] = '\0';

	return string[index];
}

void InfoBox(const char *sString) // original name unknown
{
	GetEffectPlay()->SetExternalPause(true);
	Drag_End(0, 0, 0);
	MessageBox(NULL, sString, "Info", MB_OK | MB_ICONINFORMATION | MB_TASKMODAL);
	GetEffectPlay()->SetExternalPause(false);
}

void WarningBox(const char *sString) // original name unknown
{
	GetEffectPlay()->SetExternalPause(true);
	Drag_End(0, 0, 0);
	MessageBox(NULL, sString, "Warning", MB_OK | MB_ICONWARNING | MB_TASKMODAL);
	GetEffectPlay()->SetExternalPause(false);
}

void ErrorBox(const char *sString) // original name unknown
{
	if (!s_bNoErrorBoxes)
	{
		GetEffectPlay()->SetExternalPause(true);
		Drag_End(0, 0, 0);
		MessageBox(NULL, sString, "Error", MB_OK | MB_ICONERROR | MB_TASKMODAL);
		GetEffectPlay()->SetExternalPause(false);
	}
	g_lastErrorText = sString;
}
