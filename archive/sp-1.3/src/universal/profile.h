#pragma once

// cycle counter in edx:eax, inline in this header in the Mac demo as well
inline unsigned __int64 Sys_Rdtsc()
{
	__asm rdtsc
}
