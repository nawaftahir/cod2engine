// Retail 100129c0/10012b90: PC window parameters, not the Mac window record.
#pragma once
#include <stddef.h>

struct GfxWindowParms
{
    HWND hwnd;
    int hz;
    Bool fullscreen;
    int x;
    int y;
    int width;
    int height;
    int tileCount;
    int aaSamples;
};


Bool R_CreateGameWindow(GfxWindowParms *parms);
