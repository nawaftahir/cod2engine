#pragma once

#include "../src/universal/q_shared.h"
#include "../src/renderer/tr_public.h"
extern HMODULE hGfxDll;

void Gfx_GetCameraAxis(float (*axis)[3]);
void Gfx_Init();
void Gfx_ResizeWindow(int cx, int cy);
void Gfx_ViewChanged();
void Gfx_Shutdown();
void Gfx_UpdateView();
