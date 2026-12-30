#pragma once
#define __inline__    __inline
#define __attribute__(x)
#define ALIGNED(n) __declspec(align(n))
#include <stddef.h>    
#include <math.h>      
#include <string.h>    
#include <stdlib.h>    
#include <malloc.h>    
extern "C" {
}
#include <stdarg.h>
#define __builtin_va_list         va_list
extern "C" {
long _InterlockedExchangeAdd(long volatile *, long);
long _InterlockedExchange(long volatile *, long);
long _InterlockedCompareExchange(long volatile *, long, long);
}
#pragma intrinsic(_InterlockedExchangeAdd, _InterlockedExchange, _InterlockedCompareExchange)
#define strcasecmp  strcmpi
#define strncasecmp strnicmp
#ifndef COD2_NO_XCU_DECL    
#pragma section(".CRT$XCU", read)    
#endif
