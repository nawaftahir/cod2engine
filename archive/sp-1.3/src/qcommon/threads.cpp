#include <windows.h>
#include "../client/client.h"

extern void Com_InitThreadData(int index);

// the value table of each thread sits behind one TLS slot
void *noThreadOwnershipEvent;
void *backendEvent;
volatile long smpData;
void *g_threadValues[2][5]; // main thread, render thread
DWORD threadId[3];
void *threadHandle[2];
void *renderPausedEvent;
DWORD g_dwTlsIndex;
void *renderCompletedEvent;
#ifdef COD2SP
// Unused; original name unknown.
int unusedThreadWord;
#endif // COD2SP

void Sys_InitMainThread(void)
{
    void *proc = 0;
    void *self;

    threadId[0] = GetCurrentThreadId();
    self = GetCurrentThread();
    // Original bug: passes the address of a zeroed local as the target process handle
    DuplicateHandle(proc, self, &proc, &threadHandle[0], 0, 0, 0);
    g_dwTlsIndex = TlsAlloc();
    TlsSetValue(g_dwTlsIndex, g_threadValues[0]);
    Com_InitThreadData(0);
}

static DWORD __stdcall Sys_ThreadMain(void *arg)
{
    TlsSetValue(g_dwTlsIndex, g_threadValues[1]);
    Com_InitThreadData(1);
    ((void (*)(void))arg)();
    return 0;
}

byte Sys_SpawnRenderThread(void (*threadMain)(void))
{
    renderPausedEvent = CreateEventA(0, 0, 0, 0);
    renderCompletedEvent = CreateEventA(0, 1, 1, 0);
    noThreadOwnershipEvent = CreateEventA(0, 1, 0, 0);
    backendEvent = CreateEventA(0, 0, 0, 0);
    threadHandle[1] = CreateThread(0, 0, Sys_ThreadMain, (void *)threadMain, 4, &threadId[1]);
    return threadHandle[1] != 0;
}

void Sys_ResumeThread(int index)
{
    ResumeThread(threadHandle[index]);
}

long Sys_RendererSleep(void)
{
    return InterlockedExchange(&smpData, 0);
}

void Sys_RenderCompleted(void)
{
    SetEvent(renderCompletedEvent);
}

void Sys_FrontEndSleep(void)
{
    if (WaitForSingleObject(noThreadOwnershipEvent, 0) != 0x102) {
        ResetEvent(noThreadOwnershipEvent);
        SetEvent(backendEvent);
        WaitForSingleObject(renderPausedEvent, 0xFFFFFFFF);
    }
}

void Sys_WaitRenderer(void)
{
    WaitForSingleObject(renderCompletedEvent, 0xFFFFFFFF);
}

void Sys_WakeRenderer(int value)
{
    ResetEvent(renderCompletedEvent);
    smpData = value;
    SetEvent(backendEvent);
}

int Sys_FinishRenderer(void)
{
    return WaitForSingleObject(noThreadOwnershipEvent, 0) == 0x102;
}

void Sys_StopRenderer(void)
{
    SetEvent(renderPausedEvent);
    WaitForSingleObject(noThreadOwnershipEvent, 0xFFFFFFFF);
}

int Sys_IsRenderThread(void)
{
    return GetCurrentThreadId() == threadId[1];
}

int Sys_IsMainThread(void)
{
    return GetCurrentThreadId() == threadId[0];
}

void Sys_SetValue(int valueIndex, void *data)
{
    ((void **)TlsGetValue(g_dwTlsIndex))[valueIndex] = data;
}

void *Sys_GetValue(int valueIndex)
{
    void **values = (void **)TlsGetValue(g_dwTlsIndex);
    return values[valueIndex];
}

void Sys_WaitBackendEvent(void)
{
    WaitForMultipleObjects(1, &backendEvent, 0, 0xFFFFFFFF);
}

void Sys_SuspendOtherThreads(void)
{
    DWORD cur = GetCurrentThreadId();
    int i;

    for (i = 0; i < 2; i++) {
        if (threadHandle[i] && threadId[i] && threadId[i] != cur)
            SuspendThread(threadHandle[i]);
    }
}

void Sys_ReleaseThreadOwnership(void)
{
    SetEvent(noThreadOwnershipEvent);
}

byte Sys_ReturnFalse(void)
{
    return 0;
}

// unreferenced
byte Sys_ReturnFalse2(void)
{
    return 0;
}
