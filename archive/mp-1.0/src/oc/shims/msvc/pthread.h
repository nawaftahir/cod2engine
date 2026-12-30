#ifndef COD2_MSVC_PTHREAD_H
#define COD2_MSVC_PTHREAD_H

#ifndef _WIN32
#error "shims-msvc/pthread.h is for the MSVC/Win32 build only"
#endif

#include <stdint.h>

typedef struct cod2_critsec_ { void *opaque[6]; } pthread_mutex_t;
typedef void *pthread_t;
typedef int   pthread_mutexattr_t;
typedef int   pthread_attr_t;

#define PTHREAD_MUTEX_RECURSIVE   1
#define PTHREAD_MUTEX_INITIALIZER { { 0, 0, 0, 0, 0, 0 } }

#ifndef _WINBASE_
#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) void __stdcall InitializeCriticalSection(void *);
__declspec(dllimport) void __stdcall DeleteCriticalSection(void *);
__declspec(dllimport) void __stdcall EnterCriticalSection(void *);
__declspec(dllimport) void __stdcall LeaveCriticalSection(void *);
__declspec(dllimport) int  __stdcall TryEnterCriticalSection(void *);
__declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
__declspec(dllimport) int  __stdcall CloseHandle(void *);
__declspec(dllimport) void *__stdcall GetCurrentThread(void);
#ifdef __cplusplus
}
#endif
#define COD2_CS(m) (m)
#else
#define COD2_CS(m) ((CRITICAL_SECTION *)(m))
#ifdef __cplusplus
extern "C"
#endif
__declspec(dllimport) BOOL __stdcall TryEnterCriticalSection(LPCRITICAL_SECTION);
#endif
#include <process.h>

static __inline int pthread_mutexattr_init(pthread_mutexattr_t *a)            { if (a) *a = 0; return 0; }
static __inline int pthread_mutexattr_destroy(pthread_mutexattr_t *a)         { (void)a; return 0; }
static __inline int pthread_mutexattr_settype(pthread_mutexattr_t *a, int t)  { if (a) *a = t; return 0; }

static __inline int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a) {
    (void)a; InitializeCriticalSection(COD2_CS(m)); return 0;
}
static __inline int pthread_mutex_destroy(pthread_mutex_t *m) { DeleteCriticalSection(COD2_CS(m)); return 0; }
static __inline int pthread_mutex_lock(pthread_mutex_t *m)    { EnterCriticalSection(COD2_CS(m));  return 0; }
static __inline int pthread_mutex_unlock(pthread_mutex_t *m)  { LeaveCriticalSection(COD2_CS(m));  return 0; }
static __inline int pthread_mutex_trylock(pthread_mutex_t *m) { return TryEnterCriticalSection(COD2_CS(m)) ? 0 : 16 ; }

static __inline int pthread_create(pthread_t *t, const pthread_attr_t *a,
                                   void *(*fn)(void *), void *arg) {
    uintptr_t h;
    (void)a;
    h = _beginthreadex(0, 0, (unsigned(__stdcall *)(void *))fn, arg, 0, 0);
    if (!h) return -1;
    if (t) *t = (pthread_t)h;
    return 0;
}
static __inline int pthread_join(pthread_t t, void **ret) {
    WaitForSingleObject(t, 0xFFFFFFFFu );
    if (ret) *ret = 0;
    CloseHandle(t);
    return 0;
}
static __inline pthread_t pthread_self(void) { return GetCurrentThread(); }

#endif
