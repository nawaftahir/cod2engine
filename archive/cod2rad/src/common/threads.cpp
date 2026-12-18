#include <windows.h>
#include "threads.h"

#define THREAD_LOCK_SLOTS 211

void SetProgress(int current, int total);
void AddProgress(int count);

// zero-initialized: retail .bss keeps definition order
// one object in retail: lockSlots sits 4 mod 8, which a standalone 64+ byte object never does; name unknown
struct { int threadCount; CRITICAL_SECTION threadCritSect; CRITICAL_SECTION lockSlots[THREAD_LOCK_SLOTS]; }
	UNNAMED_05713720 = { 0 };
ThreadWorkFunc_t threadWorkFunc = NULL;
int threadWorkNext = 0;
int threadWorkCount = 0;
// retail .bss has 0x6b4 unreferenced bytes after threadWorkCount (0x5714b10..0x57151c4); name and use unknown
int UNNAMED_05714b10[0x6b4 / 4] = { 0 };

static bool GetThreadWork(ThreadWorkFunc_t *func, int *workIndex)
{
	EnterCriticalSection(&UNNAMED_05713720.threadCritSect);
	if (threadWorkNext == threadWorkCount)
	{
		LeaveCriticalSection(&UNNAMED_05713720.threadCritSect);
		return false;
	}
	*func = threadWorkFunc;
	*workIndex = threadWorkNext++;
	AddProgress(1);
	LeaveCriticalSection(&UNNAMED_05713720.threadCritSect);
	return true;
}

static DWORD WINAPI ThreadProc(LPVOID param)
{
	ThreadWorkFunc_t func;
	int workIndex;

	while (GetThreadWork(&func, &workIndex))
		func(workIndex, (int)param);
	return 0;
}

void RunThreads(ThreadWorkFunc_t func, int threads)
{
	DWORD threadIds[2];
	HANDLE threadHandles[2];
	int i;

	InitializeCriticalSection(&UNNAMED_05713720.threadCritSect);
	for (i = 0; i < sizeof(UNNAMED_05713720.lockSlots) / sizeof(UNNAMED_05713720.lockSlots[0]); i++)
		InitializeCriticalSection(&UNNAMED_05713720.lockSlots[i]);
	threadWorkNext = 0;
	threadWorkFunc = func;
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
		EnterCriticalSection(&UNNAMED_05713720.lockSlots[(unsigned int)object % THREAD_LOCK_SLOTS]);
}

void Unlock(const void *object)
{
	if (UNNAMED_05713720.threadCount != 1)
		LeaveCriticalSection(&UNNAMED_05713720.lockSlots[(unsigned int)object % THREAD_LOCK_SLOTS]);
}
