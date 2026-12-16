// Windows platform types. Included from universal/q_types.h.
#pragma once
typedef struct MssSound MssSound;
struct MssSound {
    AILSOUNDINFO info;
    char data[1];
};
