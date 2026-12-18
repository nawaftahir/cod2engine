// Thread queries for the tools, which run on one thread.
void Sys_InitMainThread() {}
bool Sys_IsRenderThread() { return false; }

bool Sys_ReturnFalse1() { return false; }
bool Sys_ReturnFalse2() { return false; }
