#pragma once
#include <xstring>
#include "../src/universal/assertive.h"
#include "generic_stuff.h"
#include "../src/EffectsCore/EffectPlay.h"

struct Font_s;
struct Material;

// 0x450 bytes, defined in MiscScene.cpp
struct AppVars_t
{
	float bgColor[4];        // +0x000
	double fov;              // +0x010
	float camOffset[3];      // +0x018
	float camAngles[3];      // +0x024
	char drawAxes;           // +0x030
	char drawWindVector;     // +0x031
	char drawRoom;           // +0x032
	char drawWireframe;      // +0x033
	char effectTextured;     // +0x034
	char effectWireframe;    // +0x035
	char effectOverdraw;     // +0x036
	char pad37;              // +0x037
	HWND hWnd;               // +0x038
	bool closing;            // +0x03c
	bool bGfxInitialized;    // +0x03d
	char gamePath[1024];     // +0x03e
	bool loadingEffect;             // +0x43e
	Font_s *font;              // +0x440
	Material *white;             // +0x444
	Material *opaque;            // +0x448
	Material *additive;          // +0x44c
};
extern AppVars_t AppVars;

char *va(const char *format, ...);
void Drag_Begin(UINT nFlags, int x, int y);
void Drag_End(UINT nFlags, int x, int y);
