#include "cg_local.h"

extern int Sys_Milliseconds(void);
extern qboolean CL_Popup(const char *menu);

void CG_DrawInformation(void);

void CG_DrawInformation(void)
{
    static int lastDraw = 0;
    int ms;

    if (cg->loaded)
        return;

    ms = Sys_Milliseconds();
    if (lastDraw > ms || lastDraw <= ms - 100) {
        lastDraw = ms;
        CL_Popup("briefing");
    }
}
