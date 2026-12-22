#pragma once
#pragma optimize("y", off) // keep frame pointers, the assert handler walks the stack

extern "C" __declspec(dllimport) void __stdcall DebugBreak(void);

// the assert handler in assertive.cpp; its name is not known
extern "C" int MyAssertHandler(const char *expr, const char *file, int line, int a4, int a5);

// retail keeps asserts on; each one has its own "ignore from now on" flag
#undef assert
#define assert(expr) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( #expr, __FILE__, __LINE__, 0, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

// assert with a message; retail formats are "%s\n\t" + fmt with the expression first
#define assertMsg(expr, fmt, a1) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( va( "%s\n\t" fmt, #expr, a1 ), __FILE__, __LINE__, 0, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

// Retail level-1 assertions keep the same per-site ignore state.
#define vassert(expr, fmt, a1) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( va( "%s\n\t" fmt, #expr, a1 ), __FILE__, __LINE__, 1, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

extern int g_assertsDisabled;

#define assertFailMsg(type, msg) \
	 { \
		static bool s_assertDisable = false; \
		if ( !g_assertsDisabled && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( msg, __FILE__, __LINE__, type, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

// always fires unless asserts are off; type is the handler's 4th argument (1 for an unhandled switch case)
#define assertFail(type, fmt, a1) \
	 { \
		static bool s_assertDisable = false; \
		if ( !g_assertsDisabled && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( va( fmt, a1 ), __FILE__, __LINE__, type, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

// level-1 assert without a message (handler 4th argument 1)
#define iassert(expr) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( #expr, __FILE__, __LINE__, 1, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

// Assertion with a formatted detail line: "%s\n\t%s" around the expression and the detail.
#define assertDetail(expr, detail, type) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( va( "%s\n\t%s", #expr, detail ), __FILE__, __LINE__, type, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}

#define assert2(expr, fmt, a1, a2) assertDetail(expr, va( fmt, a1, a2 ), 0)
#define vassert2(expr, fmt, a1, a2) assertDetail(expr, va( fmt, a1, a2 ), 1)
#define assert3(expr, fmt, a1, a2, a3) assertDetail(expr, va( fmt, a1, a2, a3 ), 0)
#define assertVec3(expr, v) assertDetail(expr, va( "%g %g %g", (v)[0], (v)[1], (v)[2] ), 0)

// One extra level so macros in expr (ARRAY_COUNT) show expanded in the message, as in retail.
#define assertMsgExpanded(expr, fmt, a1) assertMsg(expr, fmt, a1)

// assert with a text of its own
#define assertText(cond, text) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(cond) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( text, __FILE__, __LINE__, 0, 1 ) ) \
			{ \
			case 0: DebugBreak(); break; \
			case 2: s_assertDisable = true; break; \
			} \
		} \
	}
