#ifndef ASSERTIVE_H
#define ASSERTIVE_H

#ifdef __cplusplus
extern "C" {
#endif

int  MyAssertHandler( const char *expression, const char *file, int line, int notification );

#ifdef __cplusplus
}
#endif

#ifdef assert
#undef assert
#endif

#define assert( exp ) \
    do \
    { \
        static int s_ignore = 0; \
        if ( !s_ignore && !( exp ) ) \
        { \
            int result = MyAssertHandler( #exp, __FILE__, __LINE__, 0 ); \
            if ( result < 0 ) \
            { \
                s_ignore = 1; \
            } \
            else if ( result > 0 ) \
            { \
                __asm { int 3 } \
            } \
        } \
    } \
    while ( 0 )

#define assertmsg( exp, msg ) \
    do \
    { \
        static int s_ignore = 0; \
        if ( !( exp ) && !s_ignore ) \
        { \
            int result = MyAssertHandler( msg, __FILE__, __LINE__, 0 ); \
            if ( result < 0 ) \
            { \
                s_ignore = 1; \
            } \
            else if ( result > 0 ) \
            { \
                __asm { int 3 } \
            } \
        } \
    } \
    while ( 0 )

#endif
