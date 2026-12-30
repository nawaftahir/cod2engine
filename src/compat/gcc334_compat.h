#ifndef GCC334_COMPAT_H
#define GCC334_COMPAT_H

#define static_assert(expr, msg)
#define _Pragma(x)
#define ALIGNED(n) __attribute__((aligned(n)))

#ifdef __cplusplus
#define _Bool bool
#endif

#endif
