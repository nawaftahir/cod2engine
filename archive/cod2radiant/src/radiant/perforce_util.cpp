// Perforce client helpers: the p4api client (headers copied under p4/) driven from the file menu.
// Built without the precompiled header: retail pulls strdict, error, strbuf from libsupp in that order.
#include <windows.h>
// This file omits frame pointers; the shared flags keep them (/Oy-).
#pragma optimize("y", on)
#define OS_NT
#include "p4/clientapi.h"

int p4HadError = 0;

// Message-box UI. StdClientUser is the RTTI name; p4HadError is set when the server reports an error.
class StdClientUser : public ClientUser
{
public:
  virtual void OutputError(const_char *errBuf);
  virtual void OutputInfo(char level, const_char *data);
  virtual void OutputText(const_char *data, int length);
};

void StdClientUser::OutputError(const_char *errBuf)
{
  HWND wnd = ::GetActiveWindow();
  ::MessageBoxA(wnd, errBuf, "Perforce Error", MB_ICONERROR);
  p4HadError = 1;
}

void StdClientUser::OutputInfo(char level, const_char *data)
{
  HWND wnd = ::GetActiveWindow();
  ::MessageBoxA(wnd, data, "Perforce Info", MB_ICONINFORMATION);
}

void StdClientUser::OutputText(const_char *data, int length)
{
  HWND wnd = ::GetActiveWindow();
  ::MessageBoxA(wnd, data, "Perforce Text", MB_ICONINFORMATION);
}

// Show the error text; true when there was an error.
static bool ShowPerforceError(Error *e)
{
  if (!e->Test())
    return false;
  HWND wnd = ::GetActiveWindow();
  StrBuf text;
  e->Fmt(&text);
  ::MessageBoxA(wnd, text.Text(), "Perforce Error", MB_ICONERROR);
  return true;
}

#define P4_COMMAND(name, command) \
bool name(int *file) \
{ \
  StdClientUser ui; \
  ClientApi client; \
  Error e; \
  client.Init(&e); \
  if (ShowPerforceError(&e)) \
    return false; \
  char *argv[1] = { (char *)file }; \
  client.SetArgv(1, argv); \
  client.Run(command, &ui); \
  if (p4HadError) \
  { \
    p4HadError = 0; \
    return false; \
  } \
  client.Final(&e); \
  if (ShowPerforceError(&e)) \
    return false; \
  return true; \
}

P4_COMMAND(P4_OpenForEdit, "edit")
P4_COMMAND(P4_AddFile, "add")
P4_COMMAND(P4_Submit, "submit")

bool P4_Sync(int *file)
{
  StdClientUser ui;
  ClientApi client;
  Error e;
  client.Init(&e);
  if (ShowPerforceError(&e))
    return false;
  char *argv[4];
  argv[0] = (char *)file;
  client.SetArgv(1, argv);
  client.Run("sync", &ui);
  if (p4HadError)
  {
    p4HadError = 0;
    return false;
  }
  client.Final(&e);
  if (ShowPerforceError(&e))
    return false;
  return true;
}

// Uncalled; retail keeps it at the end of this file.
int P4_GetField70(int *p)
{
  return p[28];
}
