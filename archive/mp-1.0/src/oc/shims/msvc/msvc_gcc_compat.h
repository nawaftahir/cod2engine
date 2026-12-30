#ifndef COD2_MSVC_GCC_COMPAT_H
#define COD2_MSVC_GCC_COMPAT_H
#ifdef _MSC_VER

#define __inline__    __inline
#define __volatile__  volatile
#define __restrict__  __restrict
#ifndef __asm__
#endif

#ifndef __attribute__
#define __attribute__(x)
#ifndef ALIGNED
#define ALIGNED(n) __declspec(align(n))
#endif
#endif

#define __alignof__(x)  __alignof(x)

#include <stddef.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#ifdef __cplusplus
extern "C" {
#endif
void *_ReturnAddress(void);
void  __debugbreak(void);
unsigned char _BitScanReverse(unsigned long *, unsigned long);
#ifdef __cplusplus
}
#endif
#pragma intrinsic(_ReturnAddress, _BitScanReverse)

#ifndef __builtin_expect
#define __builtin_expect(expr, c)  (expr)
#endif
#ifndef __builtin_offsetof
#define __builtin_offsetof(type, member)  offsetof(type, member)
#endif

#define __builtin_sqrtf(x)        sqrtf(x)
#define __builtin_sqrt(x)         sqrt(x)
#define __builtin_fabsf(x)        fabsf(x)
#define __builtin_fabs(x)         fabs(x)
#define __builtin_memset(d,c,n)   memset((d),(c),(n))
#define __builtin_memcmp(a,b,n)   memcmp((a),(b),(n))
#define __builtin_strlen(s)       strlen(s)
#define __builtin_alloca(n)       _alloca(n)
#define __builtin_bswap16(x)      _byteswap_ushort(x)
#define __builtin_bswap32(x)      _byteswap_ulong(x)
#define __builtin_bswap64(x)      _byteswap_uint64(x)
#define __builtin_return_address(lvl)  _ReturnAddress()
#define __builtin_debugtrap()     __debugbreak()
#define __builtin_prefetch(...)   ((void)0)
static __inline int __cod2_clz(unsigned x) { unsigned long i; return _BitScanReverse(&i, x) ? (int)(31 - i) : 32; }
#define __builtin_clz(x)          __cod2_clz(x)

#include <stdarg.h>
#define __builtin_va_list         va_list
#define __builtin_va_start(ap,l)  va_start(ap, l)
#define __builtin_va_end(ap)      va_end(ap)

#ifdef __cplusplus
extern "C" {
#endif
long _InterlockedExchangeAdd(long volatile *, long);
long _InterlockedExchange(long volatile *, long);
long _InterlockedCompareExchange(long volatile *, long, long);
#ifdef __cplusplus
}
#endif
#pragma intrinsic(_InterlockedExchangeAdd, _InterlockedExchange, _InterlockedCompareExchange)
#define __sync_fetch_and_add(p, v)            _InterlockedExchangeAdd((long volatile *)(p), (long)(v))
#define __sync_add_and_fetch(p, v)            (_InterlockedExchangeAdd((long volatile *)(p), (long)(v)) + (long)(v))
#define __sync_lock_test_and_set(p, v)        _InterlockedExchange((long volatile *)(p), (long)(v))
#define __sync_val_compare_and_swap(p, o, n)  _InterlockedCompareExchange((long volatile *)(p), (long)(n), (long)(o))
#define __sync_bool_compare_and_swap(p, o, n) (_InterlockedCompareExchange((long volatile *)(p), (long)(n), (long)(o)) == (long)(o))

#define strcasecmp  strcmpi
#define strncasecmp strnicmp

#pragma section(".CRT$XCU", read)
#define COD2_CONSTRUCTOR(fn)                                                 \
    static void fn(void);                                                   \
    __declspec(allocate(".CRT$XCU")) static void (*fn##__crtreg)(void) = fn;\
    static void fn(void)

#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & 0xF000) == 0x4000)
#define S_ISREG(m) (((m) & 0xF000) == 0x8000)
#endif

#if defined(_M_X64) || defined(_M_ARM64)
#define COD2_ALT_U_ ""
#else
#define COD2_ALT_U_ "_"
#endif
#define COD2_ALT(lhs, rhs) \
    __pragma(comment(linker, "/alternatename:" COD2_ALT_U_ lhs "=" COD2_ALT_U_ rhs))

#endif
#endif
