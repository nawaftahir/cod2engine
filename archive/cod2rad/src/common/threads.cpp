#include <windows.h>
#include "threads.h"

#define THREAD_LOCK_SLOTS 211

void SetProgress(int current, int total);
void AddProgress(int count);

// zero-initialized: retail .bss keeps definition order
// one object in retail: lockSlots sits 4 mod 8, which a standalone 64+ byte object never does; name unknown
struct { int threadCount; CRITICAL_SECTION threadCritSect; CRITICAL_SECTION lockSlots[THREAD_LOCK_SLOTS]; }
	UNNAMED_05713720 = { 0 };
struct ThreadWork_t { ThreadWorkFunc_t func; int workIndex; };
ThreadWork_t threadWork = { 0 };
int threadWorkCount = 0;
// retail .bss has unreferenced bytes after threadWorkCount (0x5714b10..0x57151c4): one int and 0x6ac bytes; names and use unknown
int UNNAMED_05714b10 = 0;
int UNNAMED_05714b18[0x6ac / 4] = { 0 };

static bool GetThreadWork(ThreadWork_t *work)
{
	EnterCriticalSection(&UNNAMED_05713720.threadCritSect);
	if (threadWork.workIndex == threadWorkCount)
	{
		LeaveCriticalSection(&UNNAMED_05713720.threadCritSect);
		return false;
	}
	*work = threadWork;
	threadWork.workIndex++;
	AddProgress(1);
	LeaveCriticalSection(&UNNAMED_05713720.threadCritSect);
	return true;
}

static DWORD WINAPI ThreadProc(LPVOID param)
{
	ThreadWork_t work;

	while (GetThreadWork(&work))
		work.func(work.workIndex, (int)param);
	return 0;
}

void RunThreads(ThreadWorkFunc_t func, int threads)
{
	DWORD threadIds[MAX_THREADS];
	HANDLE threadHandles[MAX_THREADS];
	int i;

	InitializeCriticalSection(&UNNAMED_05713720.threadCritSect);
	for (i = 0; i < sizeof(UNNAMED_05713720.lockSlots) / sizeof(UNNAMED_05713720.lockSlots[0]); i++)
		InitializeCriticalSection(&UNNAMED_05713720.lockSlots[i]);
	threadWork.workIndex = 0;
	threadWork.func = func;
	for (i = 0; i < threads; i++)
		threadHandles[i] = CreateThread(NULL, 0, ThreadProc, (LPVOID)i, 0, &threadIds[i]);
	WaitForMultipleObjects(threads, threadHandles, TRUE, INFINITE);
	for (i = THREAD_LOCK_SLOTS - 1; i >= 0; i--)
		DeleteCriticalSection(&UNNAMED_05713720.lockSlots[i]);
	DeleteCriticalSection(&UNNAMED_05713720.threadCritSect);
}

void RunThreadsOn(int workCount, ThreadWorkFunc_t func, int threads)
{
	int i;

	threadWorkCount = workCount;
	SetProgress(0, workCount);
	UNNAMED_05713720.threadCount = threads;
	if (threads == 1)
	{
		for (i = 0; i < threadWorkCount; i++)
		{
			func(i, 0);
			AddProgress(1);
		}
	}
	else
	{
		RunThreads(func, threads);
	}
}

void Lock(const void *object)
{
	if (UNNAMED_05713720.threadCount != 1)
		EnterCriticalSection(&UNNAMED_05713720.lockSlots[(int)((unsigned int)object % THREAD_LOCK_SLOTS)]);
}

void Unlock(const void *object)
{
	if (UNNAMED_05713720.threadCount != 1)
		LeaveCriticalSection(&UNNAMED_05713720.lockSlots[(int)((unsigned int)object % THREAD_LOCK_SLOTS)]);
}
