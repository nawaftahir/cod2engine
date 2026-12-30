#include <windows.h>

#pragma optimize("y", on)
#define OS_NT
#include "p4/clientapi.h"

int p4HadError = 0;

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

static bool ShowPerforceError(Error *e) // original name unknown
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

int P4_GetField70(int *p) // original name unknown
{
  return p[28];
}
