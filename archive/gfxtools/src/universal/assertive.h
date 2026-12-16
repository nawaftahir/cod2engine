#pragma once
// Asserts are compiled only into the tools renderer (gfx_d3d_tools.dll); the game DLL has none.
// Macro names are ours; the generated code and texts are retail's.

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
// msg is a string expression (usually va); expr is tested as a value, which orders || exits as retail (R_GetImageMemory)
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
#endif
