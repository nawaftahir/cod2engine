#pragma once

// the 64-bit exe runs up to four threads
#ifdef _WIN64
#define MAX_THREADS 4
#else
#define MAX_THREADS 2
#endif

typedef void (*ThreadWorkFunc_t)(int workIndex, int threadIndex);

void RunThreadsOn(int workCount, ThreadWorkFunc_t func, int threads);
void Lock(const void *object);
void Unlock(const void *object);
