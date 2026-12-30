#pragma once

char *va(char *format, ...);
void InfoBox(const char *sString);
void WarningBox(const char *sString);
void ErrorBox(const char *sString);
bool MakeGameRelativePath(const char *fullPath, char *relPath);
extern bool g_bGamedirValid;
void SetGamePath(const char *gamePath);
bool FS_DefaultConfigExists();
