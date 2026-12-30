#pragma once

extern "C" __declspec(dllimport) void __stdcall DebugBreak(void);

// the assert handler in assertive.cpp; its name is not known
extern "C" int MyAssertHandler(const char *expr, const char *file, int line, int a4, int a5);

// retail keeps asserts on; each one has its own "ignore from now on" flag
#undef assert
#define assert(expr) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) ) { if ( s_assertDisable ) {} else  \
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
		} } else {} \
	}

// assert with a message; retail formats are "%s\n\t" + fmt with the expression first
#define assertMsg(expr, fmt, a1) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) ) { if ( s_assertDisable ) {} else  \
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
		} } else {} \
	}

// Retail level-1 assertions keep the same per-site ignore state.
#define vassert(expr, fmt, a1) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) ) { if ( s_assertDisable ) {} else  \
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
		} } else {} \
	}

extern int g_assertsDisabled;

#define assertFailMsg(type, msg) \
	 { \
		static bool s_assertDisable = false; \
		if ( !g_assertsDisabled ) { if ( s_assertDisable ) {} else  \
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
		} } else {} \
	}

// always fires unless asserts are off; type is the handler's 4th argument (1 for an unhandled switch case)
#define assertFail(type, fmt, a1) \
	 { \
		static bool s_assertDisable = false; \
		if ( !g_assertsDisabled ) { if ( s_assertDisable ) {} else  \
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
		} } else {} \
	}
