#ifndef Q_IMPORT_H
#define Q_IMPORT_H

#define qtrue   1
#define qfalse  0

typedef int qboolean;

#define MAX_QPATH           64
#define MAX_OSPATH          256
#define MAX_TOKEN_CHARS     1024

#define MAX_FILTER_LEN      1024
#define MAX_FOUND_FILES     0x1000

#define ARRAY_COUNT( array ) ( sizeof( array ) / sizeof( ( array )[0] ) )

#ifdef __cplusplus
extern "C" {
#endif

void        COM_RestoreParseSession( char **data_p );
char       *COM_Parse( char **data_p );
char       *COM_ParseExt( char **data_p, qboolean allowLineBreaks );

void        Q_strncpyz( char *dest, const char *src, int destsize );
int         Q_stricmpn( const char *s1, const char *s2, int n );
int         Q_stricmp( const char *s1, const char *s2 );

char       *va( const char *format, ... );
void        Com_sprintf( char *dest, int size, const char *fmt, ... );
char       *CopyString( const char *in );

qboolean    Com_Filter( const char *filter, const char *name, int casesensitive );
qboolean    Com_FilterPath( const char *filter, const char *name, int casesensitive );

void        Sys_ListFilteredFiles( const char *basedir, const char *subdirs, const char *filter, char **list, int *numfiles, int maxfiles );
void        Sys_FreeFileList( char **list );
char      **Sys_ListFiles( const char *basedir, const char *filter, int *numfiles );

typedef enum
{
    PROF_TOTAL,
    PROF_CONVERT,
    PROF_UPTODATE,
    PROF_MARKFILES,
    PROF_MKDIR,
    PROF_ERRORS,
    PROF_ADD_KEY_LIST,
    PROF_ADD_CONVERT_LIST,
    PROF_FILE_OPEN,
    PROF_FILE_SEEK,
    PROF_FILE_READ,
    PROF_FILE_WRITE,
    PROF_FILE_TIME,
    PROF_FILE_WILDCARD,
    PROF_FILE_LIST,
    PROF_FILE_DELETE,
    PROF_DLL_CONVERT,
    PROF_DLL_LOAD,
    PROF_STL_FIND,
    PROF_PARSE_GDT,
    PROF_ENTRY_COMPARE,
    PROF_REL_FILENAME,
    PROF_REF_COUNT,
    PROF_CACHE_FILE,
    PROF_SERVER_PERFORCE,
    PROF_SERVER_SQL,
    PROF_SERVER_FILE_COPY,
    PROF_SERVER_CHECKSUM,

    PROF_COUNT
} profType_t;

#define PROF_DEPTH  16

__int64     RDTSC64( void );
void        ProfInit( void );
void        ProfShutdown( void );
void        ProfPrint( void );
void        ProfPause( void );
void        ProfResume( void );
void        ProfBegin( profType_t type );
void        ProfEnd( void );

#ifdef __cplusplus
}
#endif

#endif
