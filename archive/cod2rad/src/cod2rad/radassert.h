#pragma once

#include "../src/universal/assertive.h"

// Retail asserts: every assert owns one file-level "ignore" byte (cmp byte, 0), unlike the
// function-static bool of assertive.h. cond, flag, then the message part.
#define RAD_ASSERT(cond, flag, msg) \
	{ \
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
