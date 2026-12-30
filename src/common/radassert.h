#pragma once

#include "../src/universal/assertive.h"

#ifdef COD2MAP
#define RAD_ASSERT_FLAG(flag) static char flag = 0;
#else
#define RAD_ASSERT_FLAG(flag)
#endif
#define RAD_ASSERT(cond, flag, msg) \
	{ RAD_ASSERT_FLAG(flag) \
		if ( !(cond) ) { if ( (flag) ) {} else  \
		{ \
			switch ( MyAssertHandler( msg, __FILE__, __LINE__, 0, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				(flag) = 1; \
				break; \
			} \
		} } else {} \
	}
#define radAssert(cond, flag) RAD_ASSERT(cond, flag, #cond)
#define radAssertMsg(cond, flag, fmt, a1) RAD_ASSERT(cond, flag, va( "%s\n\t" fmt, #cond, a1 ))
