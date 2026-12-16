// Common engine types. Included from universal/q_types.h.
#pragma once
typedef struct directory_t directory_t;
typedef struct hunkUsed_t hunkUsed_t;
typedef struct infoParm_t infoParm_t;
typedef struct ParseThreadInfo ParseThreadInfo;
typedef struct va_info_t va_info_t;
enum FsListBehavior {
    FS_LIST_PURE_ONLY = 0,
    FS_LIST_ALL = 1
};
struct directory_t {
    char path[256];
    char gamedir[256];
};
struct hunkUsed_t {
    int permanent;
    int temp;
};
struct infoParm_t {
    char *name;
    int clearSolid;
    int surfaceFlags;
    int contents;
    int toolFlags;
};
struct ParseThreadInfo {
    parseInfo_t parseInfo[16];
    int parseInfoNum;
    const char *tokenPos;
    const char *prevTokenPos;
    char line[1024];
};
struct va_info_t {
    char va_string[2][1024];
    int index;
};
