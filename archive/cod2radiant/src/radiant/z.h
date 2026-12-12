#pragma once

// state of the Z window (Q3Radiant Z.H)
struct z_t
{
	int cursory;
	int cursorx;
	int width;
	int height;
	int timing;
	float origin[3];
	float scale;
};
extern z_t z;

void Z_Init();
void Z_MouseDown(int x, int y, int buttons);
void Z_MouseMoved(int x, int y, int buttons);
void Z_Draw();
