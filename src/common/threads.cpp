#include <windows.h>
#include "threads.h"

#define THREAD_LOCK_SLOTS 211

void SetProgress(int current, int total);
void AddProgress(int count);

// original name unknown
struct { int threadCount; CRITICAL_SECTION threadCritSect; CRITICAL_SECTION lockSlots[THREAD_LOCK_SLOTS]; }
	threadGlob = { 0 };
struct ThreadWork_t { ThreadWorkFunc_t func; int workIndex; };
ThreadWork_t threadWork = { 0 };
int threadWorkCount = 0;
// original names unknown
int threadUnused1 = 0;
int threadUnused2[0x6ac / 4] = { 0 };

static bool GetThreadWork(ThreadWork_t *work)
{
	EnterCriticalSection(&threadGlob.threadCritSect);
	if (threadWork.workIndex == threadWorkCount)
	{
		LeaveCriticalSection(&threadGlob.threadCritSect);
		return false;
	}
	*work = threadWork;
	threadWork.workIndex++;
	AddProgress(1);
	LeaveCriticalSection(&threadGlob.threadCritSect);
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

	InitializeCriticalSection(&threadGlob.threadCritSect);
	for (i = 0; i < sizeof(threadGlob.lockSlots) / sizeof(threadGlob.lockSlots[0]); i++)
		InitializeCriticalSection(&threadGlob.lockSlots[i]);
	threadWork.workIndex = 0;
	threadWork.func = func;
	for (i = 0; i < threads; i++)
		threadHandles[i] = CreateThread(NULL, 0, ThreadProc, (LPVOID)i, 0, &threadIds[i]);
	WaitForMultipleObjects(threads, threadHandles, TRUE, INFINITE);
	for (i = THREAD_LOCK_SLOTS - 1; i >= 0; i--)
		DeleteCriticalSection(&threadGlob.lockSlots[i]);
	DeleteCriticalSection(&threadGlob.threadCritSect);
}

void RunThreadsOn(int workCount, ThreadWorkFunc_t func, int threads)
{
	int i;

	threadWorkCount = workCount;
	SetProgress(0, workCount);
	threadGlob.threadCount = threads;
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
	if (threadGlob.threadCount != 1)
		EnterCriticalSection(&threadGlob.lockSlots[(int)((unsigned int)object % THREAD_LOCK_SLOTS)]);
}

void Unlock(const void *object)
{
	if (threadGlob.threadCount != 1)
		LeaveCriticalSection(&threadGlob.lockSlots[(int)((unsigned int)object % THREAD_LOCK_SLOTS)]);
}
