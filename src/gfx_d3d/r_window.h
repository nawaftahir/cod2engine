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
