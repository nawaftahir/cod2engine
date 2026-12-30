#pragma once
#include <xstring>
#include "../src/universal/assertive.h"
#include "generic_stuff.h"
#include "../src/EffectsCore/EffectPlay.h"

struct Font_s;
struct Material;

struct AppVars_t
{
	float bgColor[4];
	double fov;
	float camOffset[3];
	float camAngles[3];
	char drawAxes;
	char drawWindVector;
	char drawRoom;
	char drawWireframe;
	char effectTextured;
	char effectWireframe;
	char effectOverdraw;
	char pad37;
	HWND hWnd;
	bool closing;
	bool bGfxInitialized;
	char gamePath[1024];
	bool loadingEffect;
	Font_s *font;
	Material *white;
	Material *opaque;
	Material *additive;
};
extern AppVars_t AppVars;

extern "C" char *va(const char *format, ...);
void Drag_Begin(UINT nFlags, int x, int y);
void Drag_End(UINT nFlags, int x, int y);
