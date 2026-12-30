#include "gfx.h"
#include "../universal/memfile.h"
void R_ClearFogs()
{
    memset(rg.fogSettings, 0, sizeof(rg.fogSettings));
    rg.fogIndex = 0;
}












void R_SetFog(int fogvar, float start, float end, byte r, byte g, byte b, float density)
{
#line 23
    assert( fogvar > FOG_NONE && fogvar < FOG_COUNT );
    assertMsg( start < end, va("start = %f, end = %f\n", start, end) );
    Byte4SetRgba(rg.fogSettings[fogvar].color.array, r, g, b, 0xff);
    rg.fogSettings[fogvar].fogStart = start;
    rg.fogSettings[fogvar].fogEnd = end;
#ifdef GFX_TOOLS
    rg.fogSettings[fogvar].registered = 1;
#endif
    rg.fogSettings[fogvar].clearScreen = 0;
    if (density >= 1.0f)
    {
        rg.fogSettings[fogvar].techniqueOffset = (GfxFogOffset)1;
        rg.fogSettings[fogvar].drawSky = 1;
        rg.fogSettings[fogvar].density = 1.0f;
    }
    else {
        rg.fogSettings[fogvar].techniqueOffset = (GfxFogOffset)2;
        rg.fogSettings[fogvar].drawSky = 1;
        rg.fogSettings[fogvar].density = density;
    }
#ifndef GFX_TOOLS
    rg.fogSettings[fogvar].registered = 1;
#endif
}
void R_SwitchFog(int fogvar, int startTime, int transitionTime)
{
    assertInt( fogvar >= FOG_NONE && fogvar < FOG_COUNT, fogvar );
    assert( fogvar == FOG_NONE || rg.fogSettings[fogvar].registered );
    rg.fogIndex = fogvar;
    if (rg.fogSettings[2].registered)
    {
        rg.fogSettings[3] = rg.fogSettings[2];
    }
    else
    {
        rg.fogSettings[3] = rg.fogSettings[fogvar];
        transitionTime = 0;
    }
    rg.fogSettings[4] = rg.fogSettings[fogvar];
    if (!transitionTime)
    {
        rg.fogSettings[4].startTime = 0;
        rg.fogSettings[4].finishTime = 0;
    }
    else
    {
        rg.fogSettings[4].startTime = startTime;
        rg.fogSettings[4].finishTime = startTime + transitionTime;
    }
}

void R_ArchiveFogState(MemoryFile *memFile)
{
    MemFile_ArchiveData(memFile, sizeof(rg.fogSettings), rg.fogSettings);
    MemFile_ArchiveData(memFile, sizeof(rg.fogIndex), &rg.fogIndex);
}

int marker_r_fog;
