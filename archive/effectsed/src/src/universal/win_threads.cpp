// Thread queries for the tools, which run on one thread.
#include "assertive.h"

void Sys_InitMainThread() {}
extern "C" bool Sys_IsRenderThread() { return false; }
extern "C" bool Sys_IsMainThread() { return true; }

static void *s_sysValues[4];

void Sys_SetValue(int valueIndex, void *data)
{
    s_sysValues[valueIndex] = data;
}

void *Sys_GetValue(int valueIndex)
{
    return s_sysValues[valueIndex];
}

bool Sys_ReturnFalse1() { return false; }
bool Sys_ReturnFalse2() { return false; }
