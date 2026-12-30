#include "assertive.h"

void Sys_InitMainThread() {}
bool Sys_IsRenderThread() { return false; }
#ifndef COD2RAD
bool Sys_IsMainThread() { return true; }

static void *s_sysValues[6];

void Sys_SetValue(int valueIndex, void *data)
{
    s_sysValues[valueIndex] = data;
}

void *Sys_GetValue(int valueIndex)
{
    return s_sysValues[valueIndex];
}
#endif

#ifndef COD2MAP
bool Sys_ReturnFalse1() { return false; } // original name unknown
bool Sys_ReturnFalse2() { return false; }
#endif
