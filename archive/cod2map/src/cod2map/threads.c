/*
threads.c — Threading utilities

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"
#include <windows.h>

int numthreads = -1;

struct _RTL_CRITICAL_SECTION crit;

int   threaded;
int   dispatch;
static int enter;
int   UNNAMED_151be34[2] = { 0 }; /* not referenced in retail, original name unknown */
int   oldf;
int   pacifier;
int   workcount;
void (*workfunction)(int);


/*
================
ThreadSetDefault

Detects CPU count and sets numthreads.
================
*/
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

/*
================
ThreadLock
================
*/
void ThreadLock(void)
{
  if ( !threaded )
    return;
  EnterCriticalSection(&crit);
  if ( enter )
    Error("Recursive ThreadLock\n");
  enter = 1;
}

/*
================
ThreadUnlock
================
*/
void ThreadUnlock(void)
{
  if ( !threaded )
    return;
  if ( !enter )
    Error("ThreadUnlock without lock\n");
  enter = 0;
  LeaveCriticalSection(&crit);
}

/*
================
RunThreadsOn

Creates worker threads and waits for completion.
================
*/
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

/*
================
GetThreadWork

Returns the next work item, or -1 when done.
================
*/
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

/*
================
ThreadWorkerFunction

Worker thread loop, gets work items and calls the work function.
================
*/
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

/*
================
RunThreadsOnIndividual

Sets the work function and dispatches via RunThreadsOn.
================
*/
void RunThreadsOnIndividual(int workcnt, int showpacifier, void (*func)(int))
{
  if ( numthreads == -1 )
    ThreadSetDefault();
  workfunction = func;
  RunThreadsOn(workcnt, showpacifier, ThreadWorkerFunction);
}
