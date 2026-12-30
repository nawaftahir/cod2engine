/*
threads.c - Threading utilities

By Rose.
*/

#include "cod2map.h"
#include <windows.h>

int numthreads = -1;

struct _RTL_CRITICAL_SECTION crit;

int   threaded;
int   dispatch;
static int enter;
int   oldf;
int   pacifier;
int   workcount;
void (*workfunction)(int);

void ThreadSetDefault(void)
{
	SYSTEM_INFO info;

	if (numthreads == -1)	// not set manually
	{
		GetSystemInfo (&info);
		numthreads = info.dwNumberOfProcessors;
		if (numthreads < 1 || numthreads > 32)
			numthreads = 1;
	}

	qprintf ("%i threads\n", numthreads);
}

void ThreadLock(void)
{
  if ( !threaded )
    return;
  EnterCriticalSection(&crit);
  if ( enter )
    Error("Recursive ThreadLock\n");
  enter = 1;
}

void ThreadUnlock(void)
{
  if ( !threaded )
    return;
  if ( !enter )
    Error("ThreadUnlock without lock\n");
  enter = 0;
  LeaveCriticalSection(&crit);
}

void RunThreadsOn(int workcnt, int showpacifier, void (*func)(int))
{
  int threadid[64];
  HANDLE threadhandle[64];
  int i;
  int start, end;

  start = I_FloatTime();
  dispatch = 0;
  workcount = workcnt;
  oldf = -1;
  pacifier = showpacifier;
  threaded = 1;

  InitializeCriticalSection(&crit);

  if ( numthreads == 1 )
  {
    func(0);
  }
  else
  {
    for ( i = 0; i < numthreads; i++ )
      threadhandle[i] = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)func, (LPVOID)i, 0, (LPDWORD)&threadid[i]);

    for ( i = 0; i < numthreads; i++ )
      WaitForSingleObject(threadhandle[i], INFINITE);
  }
  DeleteCriticalSection(&crit);

  threaded = 0;
  end = I_FloatTime();
  if ( pacifier )
    _printf(" (%i)\n", end - start);
}

int GetThreadWork(void)
{
  int r;
  int f;

  ThreadLock();

  if ( dispatch == workcount )
  {
    ThreadUnlock();
    return -1;
  }

  f = 10 * dispatch / workcount;
  if ( f != oldf )
  {
    oldf = f;
    if ( pacifier )
      _printf("%i...", f);
  }

  r = dispatch;
  dispatch++;
  ThreadUnlock();

  return r;
}

void ThreadWorkerFunction(int threadnum)
{
  int work;

  while ( 1 )
  {
    work = GetThreadWork();
    if ( work == -1 )
      break;
    qprintf("thread %i, work %i\n", threadnum, work);
    workfunction(work);
  }
}

void RunThreadsOnIndividual(int workcnt, int showpacifier, void (*func)(int))
{
  if ( numthreads == -1 )
    ThreadSetDefault();
  workfunction = func;
  RunThreadsOn(workcnt, showpacifier, ThreadWorkerFunction);
}
