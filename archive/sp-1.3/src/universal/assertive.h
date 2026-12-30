#pragma once

#ifdef GFX_DLL
// Asserts are compiled only into the tools renderer (gfx_d3d_tools.dll); the game DLL has none.
// The original macro names are unknown.

#ifdef GFX_TOOLS
extern "C" __declspec(dllimport) void __stdcall DebugBreak(void);

// renderer forwarder to the host's assert handler (common.cpp); name unconfirmed
int RI_AssertHandler(const char *expr, const char *file, int line, int type, int skipFrames);

#define ASSERT_STRING(x) #x
#define ASSERT_BODY(expr, text, type) \
	{ \
		static char s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( RI_AssertHandler( text, __FILE__, __LINE__, type, 1 ) ) \
			{ \
			case 2: \
				s_assertDisable = 1; \
				break; \
			case 0: \
				DebugBreak(); \
				break; \
			} \
		} \
	}

#define ARRAY_COUNT(array) \
	(sizeof(array) / (sizeof(array[0]) * (sizeof(array) != 4 || sizeof(array[0]) <= 4)))

#undef assert
#define assert(expr) ASSERT_BODY(expr, #expr, 0)
// msg is a string expression (usually va); expr is tested as a value
#define assertMsg(expr, msg) ASSERT_BODY(!(expr) == 0, va( "%s\n\t%s", #expr, msg ), 0)
// prints the value; both texts are macro expanded
#define assertInt(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %i", "(" ASSERT_STRING(expr) ")", value ), 0)
#define assertFloat(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %g", "(" ASSERT_STRING(expr) ")", value ), 0)

// sanity checks: type 1
#define sanity(expr) ASSERT_BODY(expr, #expr, 1)
#define sanityMsg(expr, msg) ASSERT_BODY(expr, va( "%s\n\t%s", #expr, msg ), 1)
#define sanityInt(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %i", "(" ASSERT_STRING(expr) ")", value ), 1)
#define sanityFloat(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %g", "(" ASSERT_STRING(expr) ")", value ), 1)
// reached only by mistake, for example an unhandled switch case
extern int alwaysfails;
#define assertFail(msg) ASSERT_BODY(alwaysfails, msg, 0)
#define sanityFail(msg) ASSERT_BODY(alwaysfails, msg, 1)
#define assertDetail(expr, detail, type) ASSERT_BODY(!(expr) == 0, va( "%s\n\t%s", #expr, detail ), type)
#define assertVec3(expr, v) assertDetail(expr, va( "%g %g %g", (v)[0], (v)[1], (v)[2] ), 0)
#define assertFailMsg(type, msg) ASSERT_BODY(alwaysfails, msg, type)
#else
#undef assert
#define assert(expr) ((void)0)
#define assertMsg(expr, msg) ((void)0)
#define assertInt(expr, value) ((void)0)
#define assertFloat(expr, value) ((void)0)
#define sanity(expr) ((void)0)
#define sanityMsg(expr, msg) ((void)0)
#define sanityInt(expr, value) ((void)0)
#define sanityFloat(expr, value) ((void)0)
#define assertFail(msg) ((void)0)
#define sanityFail(msg) ((void)0)
#define assertDetail(expr, detail, type) ((void)0)
#define assertVec3(expr, v) ((void)0)
#define assertFailMsg(type, msg) ((void)0)
#endif
#else
#undef assert
#ifdef NDEBUG

#define assert(expr)
#define iassert(expr)
#define assertMsg(expr, fmt, a1)
#define assertMsgExpanded(expr, fmt, a1)
#define vassert(expr, fmt, a1)
#define assert2(expr, fmt, a1, a2)
#define vassert2(expr, fmt, a1, a2)
#define assert3(expr, fmt, a1, a2, a3)
#define assertVec3(expr, v)
#define assertInt(expr, value)
#define assertFloat(expr, value)
#define assertText(cond, text)
#define assertDetail(expr, detail, type)
#define assertFail(type, fmt, a1)
#define assertFailMsg(type, msg)

#else

#ifndef EXTERN_C
#define EXTERN_C extern "C"
#endif
#pragma optimize("y", off) // keep frame pointers, the assert handler walks the stack

EXTERN_C __declspec(dllimport) void __stdcall DebugBreak(void);

// the assert handler in assertive.cpp; its name is not known
EXTERN_C int MyAssertHandler(const char *expr, const char *file, int line, int a4, int a5);

// asserts stay on in release; each one has its own "ignore from now on" flag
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

// assert with a message; the format is "%s\n\t" + fmt with the expression first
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

// Level-1 assertions keep the same per-site ignore state.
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

EXTERN_C int g_assertsDisabled;

#define assertFailMsg(type, msg) \
	 { \
		static char s_assertDisable = 0; \
		if ( !g_assertsDisabled && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( msg, __FILE__, __LINE__, type, 1 ) ) \
			{ \
			case 2: \
				s_assertDisable = 1; \
				break; \
			case 0: \
				DebugBreak(); \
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
// prints the value
#define assertInt(expr, value) assertMsg((expr), "(" #value ") = %i", value)
#define assertFloat(expr, value) assertMsg((expr), "(" #value ") = %g", value)

// One extra level so macros in expr (ARRAY_COUNT) show expanded in the message.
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
#endif
#endif // GFX_DLL
