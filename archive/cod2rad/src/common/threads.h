#pragma once

typedef void (*ThreadWorkFunc_t)(int workIndex, int threadIndex);

void RunThreadsOn(int workCount, ThreadWorkFunc_t func, int threads);
void Lock(const void *object);
void Unlock(const void *object);
