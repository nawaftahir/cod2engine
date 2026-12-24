#include "cod2map.h"
#include <windows.h>

void MutexLock(void *m)
{
  CRITICAL_SECTION *crit;

  if ( !m )
    return;
  crit = (CRITICAL_SECTION *)m;
  EnterCriticalSection(crit);
}

void MutexUnlock(void *m)
{
  CRITICAL_SECTION *crit;

  if ( !m )
    return;
  crit = (CRITICAL_SECTION *)m;
  LeaveCriticalSection(crit);
}

void *MutexAlloc(void)
{
  CRITICAL_SECTION *crit;

  if ( numthreads == 1 )
    return NULL;
  crit = (CRITICAL_SECTION *)malloc(sizeof(CRITICAL_SECTION));
  InitializeCriticalSection(crit);
  return (void *)crit;
}
