#pragma once

#ifdef GFX_DLL


#define ARRAY_COUNT(array) \
	(sizeof(array) / (sizeof(array[0]) * (sizeof(array) != 4 || sizeof(array[0]) <= 4)))

#ifdef GFX_TOOLS
extern "C" __declspec(dllimport) void __stdcall DebugBreak(void);

// original name unknown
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

#undef assert
#define assert(expr) ASSERT_BODY(expr, #expr, 0)
#define assertMsg(expr, msg) ASSERT_BODY(!(expr) == 0, va( "%s\n\t%s", #expr, msg ), 0)
#define assertInt(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %i", "(" ASSERT_STRING(expr) ")", value ), 0)
#define assertFloat(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %g", "(" ASSERT_STRING(expr) ")", value ), 0)

#define sanity(expr) ASSERT_BODY(expr, #expr, 1)
#define sanityMsg(expr, msg) ASSERT_BODY(expr, va( "%s\n\t%s", #expr, msg ), 1)
#define sanityInt(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %i", "(" ASSERT_STRING(expr) ")", value ), 1)
#define sanityFloat(expr, value) \
	ASSERT_BODY(expr, va( "%s\n\t(" ASSERT_STRING(value) ") = %g", "(" ASSERT_STRING(expr) ")", value ), 1)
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
#pragma optimize("y", off)

EXTERN_C __declspec(dllimport) void __stdcall DebugBreak(void);

// original name unknown
EXTERN_C int MyAssertHandler(const char *expr, const char *file, int line, int a4, int a5);

#ifdef _WIN64
#define ASSERT_IF(failed, body) if ( failed ) { if ( s_assertDisable ) {} else body } else {}

EXTERN_C int g_assertsDisabled;

#define ASSERT_BODY(expr, text, type) \
	 { \
		static bool s_assertDisable = false; \
		ASSERT_IF( !(expr), \
		{ \
			switch ( MyAssertHandler( text, __FILE__, __LINE__, type, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} ) \
	}

#define assert(expr) ASSERT_BODY(expr, #expr, 0)
#define assertMsg(expr, fmt, a1) ASSERT_BODY(expr, va( "%s\n\t" fmt, #expr, a1 ), 0)
#define assertText(cond, text) ASSERT_BODY(cond, text, 0)
#define assertDetail(expr, detail, type) ASSERT_BODY(expr, va( "%s\n\t%s", #expr, detail ), type)

#define iassert(expr) ASSERT_BODY(expr, #expr, 1)
#define vassert(expr, fmt, a1) ASSERT_BODY(expr, va( "%s\n\t" fmt, #expr, a1 ), 1)

#define assertFail(type, fmt, a1) ASSERT_BODY(g_assertsDisabled, va( fmt, a1 ), type)
#define assertFailMsg(type, msg) \
	 { \
		static char s_assertDisable = 0; \
		ASSERT_IF( !g_assertsDisabled, \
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
		} ) \
	}
#else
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

#define assert2(expr, fmt, a1, a2) assertDetail(expr, va( fmt, a1, a2 ), 0)
#define vassert2(expr, fmt, a1, a2) assertDetail(expr, va( fmt, a1, a2 ), 1)
#define assert3(expr, fmt, a1, a2, a3) assertDetail(expr, va( fmt, a1, a2, a3 ), 0)
#define assertVec3(expr, v) assertDetail(expr, va( "%g %g %g", (v)[0], (v)[1], (v)[2] ), 0)
#define assertInt(expr, value) assertMsg((expr), "(" #value ") = %i", value)
#define assertFloat(expr, value) assertMsg((expr), "(" #value ") = %g", value)

#define assertMsgExpanded(expr, fmt, a1) assertMsg(expr, fmt, a1)
#endif
#endif
