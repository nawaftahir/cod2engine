#pragma once

struct ContentFlag_t
{
    const char *name;
    int flags;
};

extern const ContentFlag_t contentFlagNames[];
extern const ContentFlag_t toolFlagNames[];

int ParseFlags(const char **parsePtr, const char *keyword, const ContentFlag_t *table);
void WriteContents(AbstractFileWrapper *f, int flags);
void WriteToolFlags(AbstractFileWrapper *f, int flags);
