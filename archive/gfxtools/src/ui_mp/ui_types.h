// UI types. Included from universal/q_types.h.
#pragma once
typedef struct ItemKeyHandler ItemKeyHandler;
struct ItemKeyHandler {
    int key;
    const char *action;
    intptr_t next;
};
