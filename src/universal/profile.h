#pragma once

inline unsigned __int64 Sys_Rdtsc()
{
	__asm rdtsc
}
