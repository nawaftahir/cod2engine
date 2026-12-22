#pragma once

bool SS_FunctionsAvailable();
bool SS_TestConnection();
bool SS_IsUnderControl(const char *path);
bool SS_Add(const char *path);
bool SS_CheckIn(const char *path);
bool SS_CheckOut(const char *path);
bool SS_UndoCheckOut(const char *path);
bool SS_IsCheckedOut(const char *path);
bool SS_IsCheckedOutByMe(const char *path);
bool SS_ListCheckOuts(const char *path, CString *user, int *count);
