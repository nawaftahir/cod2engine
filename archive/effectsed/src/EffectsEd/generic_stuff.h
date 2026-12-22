#pragma once

// the editor has its own va; files that also see the engine's va(const char *) call that one
char *va(char *format, ...);
void InfoBox(const char *sString);
void WarningBox(const char *sString);
void ErrorBox(const char *sString);
bool MakeGameRelativePath(const char *fullPath, char *relPath);
extern bool g_bGamedirValid;
void SetGamePath(const char *gamePath);
bool FS_DefaultConfigExists(); // in com_files.cpp
