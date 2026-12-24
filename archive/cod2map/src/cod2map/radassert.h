#pragma once

#include "../src/universal/assertive.h"

// Retail asserts: every assert owns one block-static "ignore" byte. cond, flag (unused), then the message part.
#define RAD_ASSERT(cond, flag, msg) \
	{ static char s_assertDisable = 0; \
		if ( !(cond) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( msg, __FILE__, __LINE__, 0, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = 1; \
				break; \
			} \
		} \
	}
#define radAssert(cond, flag) RAD_ASSERT(cond, flag, #cond)
#define radAssertMsg(cond, flag, fmt, a1) RAD_ASSERT(cond, flag, va( "%s\n\t" fmt, #cond, a1 ))
