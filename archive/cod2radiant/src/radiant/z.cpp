#include "stdafx.h"
#include "z.h"
#include "PrefsDlg.h"
#include <math.h>
#include "../src/universal/com_math.h"
#include <stdio.h>
#include "../src/universal/assertive.h"
#include "../src/universal/q_shared.h"

z_t z;








#include "refexport.h"






















extern const float colorBlue[4];


extern int g_zAxisInit;

#define assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }
#define ARRAY_COUNT(a) (sizeof(a) / sizeof(a[0]))
#define AltDown() ((bool)((unsigned)GetAsyncKeyState(VK_MENU) >> 15 & 1))

// 0x0047aea0 (41 B)
void Z_Init(void)
{
	z.origin[0] = 0;
	z.origin[1] = 20;
	z.origin[2] = 46;
	z.scale = 1.0f;
}

// 0x0047aed0: pick ray for a z view drag at window row y
void Z_GetPickRay(int y, float *origin, float *dir)
{
	VectorCopy(z.origin, origin);
	origin[2] += (y - z.height / 2) / z.scale;
	origin[1] = -262144.0f;
	brush_t *b = selected_brushes.next;
	if (b != &selected_brushes)
		origin[0] = (b->def->mins[0] + b->def->maxs[0]) * 0.5f;
	VectorSet(dir, 0, 1, 0);
}

// 0x0047af50
void Z_MouseDown(int x, int y, int buttons)
{
	int cx, cy;
	float vup[3], vright[3], org[3], dir[3];

	Sys_GetCursorPos(&cx, &cy);
	z.cursorx = cx;
	z.cursory = cy;
	vup[0] = 0;
	vup[1] = 0;
	vup[2] = 1.0f / z.scale;
	Z_GetPickRay(y, org, dir);
	vright[0] = 0;
	vright[1] = 0;
	vright[2] = 0;

	int nMouseButton = g_PrefsDlg.m_nMouseButtons == 2 ? MK_RBUTTON : MK_MBUTTON;
	if (buttons == MK_LBUTTON || buttons == (MK_LBUTTON | MK_SHIFT) || buttons == MK_MBUTTON
		|| buttons == (nMouseButton | MK_SHIFT | MK_CONTROL))
	{
		Drag_Begin(x, y, buttons, vright, vup, org, dir, 0);
		return;
	}
	if (buttons == (MK_CONTROL | nMouseButton) || buttons == (MK_CONTROL | MK_LBUTTON))
	{
		g_pParentWnd->GetCamera()->Camera().origin[2] = org[2];
		g_nUpdateBits |= 0xd;
	}
}

// 0x0047b030 (8 B)
void Z_MouseUp(int x, int y, int buttons)
{
	Drag_MouseUp(buttons);
}

// 0x0047b040
void Z_MouseMoved(int x, int y, int buttons)
{
	if (!buttons)
		return;
	if (buttons == MK_LBUTTON)
	{
		if (g_qeglobals.d_dragSelected || g_qeglobals.d_dragDeselected)
		{
			// same test as XY_MouseMoved, never true here
			if (buttons == 5 || buttons == 9 && AltDown() || buttons == 13)
			{
				Z_MouseDown(x, y, buttons);
				return;
			}
			g_qeglobals.d_dragSelected = false;
			g_qeglobals.d_dragDeselected = false;
			return;
		}
		float origin[3], dir[3];
		Z_GetPickRay(y, origin, dir);
		Drag_MouseMoved(x, y, 1, origin, dir);
		g_nUpdateBits |= 0x10a;
		return;
	}
	if (buttons == MK_RBUTTON)
	{
		int cx, cy;
		Sys_GetCursorPos(&cx, &cy);
		if (cy != z.cursory)
		{
			z.origin[2] += (float)(cy - z.cursory);
			SetCursorPos(z.cursorx, z.cursory);
			g_nUpdateBits |= 8;
		}
		return;
	}
	int nMouseButton = g_PrefsDlg.m_nMouseButtons == 2 ? MK_RBUTTON : MK_MBUTTON;
	if (buttons == (nMouseButton | MK_CONTROL) || buttons == (MK_LBUTTON | MK_CONTROL))
	{
		g_pParentWnd->GetCamera()->Camera().origin[2] = (float)(y - z.height / 2) / z.scale;
		g_nUpdateBits |= 0xd;
	}
}

// 0x0047b180
void Z_DrawGrid(void)
{
	GfxPointVertex verts[0x552];
	char text[32];
	unsigned color;
	vec3_t pts[2];
	float zz;

	int w = (int)(z.width * 0.5f / z.scale);
	int h = (int)(z.height * 0.5f / z.scale);
	float zb = z.origin[2] - h;
	if (zb < region_mins[2])
		zb = region_mins[2];
	zb = floorf(zb / 64) * 64;
	float zt = z.origin[2] + h;
	if (zt > region_maxs[2])
		zt = region_maxs[2];
	zt = ceilf(zt / 64) * 64;

	re.ColorToBytes(g_qeglobals.d_savedinfo.colors[3], &color);
	VectorSet(pts[0], 0, zb, 0);
	VectorSet(pts[1], 0, zt, 0);
	OrientationPosToWorld(&g_qeglobals.d_orient, pts[0], verts[0].xyz);
	OrientationPosToWorld(&g_qeglobals.d_orient, pts[1], verts[1].xyz);
	*(unsigned *)verts[0].color = color;
	*(unsigned *)verts[1].color = color;
	int vertCount = 2;
	for (zz = zb; zz < zt; zz += 64)
	{
		VectorSet(pts[0], -w, zz, 0);
		VectorSet(pts[1], w, zz, 0);
		vertCount = R_Add3DLine(verts, pts[0], pts[1], &color, 1, vertCount, 0x552);
	}

	if (g_qeglobals.d_showgrid && g_qeglobals.d_gridsize * z.scale >= 4 && !Vector4Compare(g_qeglobals.d_savedinfo.colors[2], g_qeglobals.d_savedinfo.colors[1]))
	{
		re.ColorToBytes(g_qeglobals.d_savedinfo.colors[2], &color);
		for (zz = zb; zz < zt; zz += g_qeglobals.d_gridsize)
		{
			if ((int)zz & 63)
			{
				VectorSet(pts[0], -w, zz, 0);
				VectorSet(pts[1], w, zz, 0);
				vertCount = R_Add3DLine(verts, pts[0], pts[1], &color, 1, vertCount, 0x552);
			}
		}
	}
	if (vertCount)
		re.AddLines(vertCount / 2, 1, verts);

	vec3_t pos, axis[2];
	VectorSet(pos, 1 - w, 0, 0);
	VectorSet(axis[0], 1.0f / z.scale, 0, 0);
	VectorSet(axis[1], 0, -1.0f / z.scale, 0);
	for (zz = zb; zz < zt; zz += 64)
	{
		sprintf(text, "%i", (int)zz);
		pos[1] = zz;
		re.DrawText(text, g_qeglobals.d_font_list, pos, axis[0], axis[1], g_qeglobals.d_savedinfo.colors[8]);
	}
}

// 0x0047b6c0
void ZDrawCameraIcon(void)
{
	GfxPointVertex verts[16];
	unsigned color;
	float x = 0.0f;
	int xCam = z.width / 4;
	float y = g_pParentWnd->GetCamera()->Camera().origin[2];

	re.ColorToBytes(colorBlue, &color);
	int vertCount = 0;
	vertCount = Draw_AddLine2D(x - xCam, y, x, y + 8, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x + xCam, y, x, y + 8, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x + xCam, y, x, y - 8, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x - xCam, y, x, y - 8, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x - xCam, y, x + xCam, y, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x + xCam, y, x + xCam, y - 48, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x - xCam, y - 48, x + xCam, y - 48, &color, 1, vertCount, 16, verts);
	vertCount = Draw_AddLine2D(x - xCam, y - 48, x - xCam, y, &color, 1, vertCount, 16, verts);
#line 278
	assert1( vertCount == ARRAY_COUNT( verts ) );
	if (vertCount)
		re.AddLines(vertCount / 2, 1, verts);
}

// 0x0047ba90
void Z_Draw(void)
{
	GfxPointVertex lineVerts[681];
	GfxPointVertex boxVerts[681];
	brush_t *brush;
	unsigned color, lineColor;
	float top, bottom;
	vec4_t brushColor;
	vec3_t orgTop, orgBottom, dirDown, dirUp;
	vec3_t origin;
	float axis[3][3];

	int w = z.width / 3;
	if (!active_brushes.next)
		return;

	VectorSet(origin, 0, z.origin[2], 0);
	VectorSet(axis[0], 0, 0, 1);
	VectorSet(axis[1], -1, 0, 0);
	VectorSet(axis[2], 0, 1, 0);
	re.SetupZ(origin, axis[0], z.scale);
	Z_DrawGrid();

	VectorSet(dirUp, 0, 0, 1);
	VectorSet(dirDown, 0, 0, -1);
	VectorCopy(z.origin, orgTop);
	orgTop[2] = 131072.0f;
	VectorCopy(z.origin, orgBottom);
	orgBottom[2] = -131072.0f;

	re.ColorToBytes(colorWhite, &color);
	int boxCount = 0;
	int width = (int)(w * 2 * z.scale);
	int lineCount = 0;
	for (brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
	{
		if (brush->def->mins[0] >= z.origin[0] || brush->def->maxs[0] <= z.origin[0]
			|| brush->def->mins[1] >= z.origin[1] || brush->def->maxs[1] <= z.origin[1])
			continue;
		if (!Brush_Ray(orgTop, dirDown, brush, &top, NULL))
			continue;
		top = 131072.0f - top;
		if (!Brush_Ray(orgBottom, dirUp, brush, &bottom, NULL))
			continue;
		bottom = bottom - 131072.0f;
#line 350
		assert( brush->owner );
		assert( brush->owner->def );
		assert( brush->owner->def == brush->def->owner );
		assert( brush->owner->def->eclass );
		brushColor[0] = brush->owner->def->eclass->color[0];
		brushColor[1] = brush->owner->def->eclass->color[1];
		brushColor[2] = brush->owner->def->eclass->color[2];
		brushColor[3] = brush->owner->def->eclass->color[3];
		Brush_GetEntityLineColor(brush->def, brushColor, brushColor);
		re.ColorToBytes(brushColor, &lineColor);
		lineCount = Draw_AddLine2D(0, bottom, 0, top, &lineColor, width, lineCount, 681, lineVerts);
		boxCount = Draw_AddLine2D(-w, bottom, w, bottom, &color, 1, boxCount, 681, boxVerts);
		boxCount = Draw_AddLine2D(w, bottom, w, top, &color, 1, boxCount, 681, boxVerts);
		boxCount = Draw_AddLine2D(w, top, -w, top, &color, 1, boxCount, 681, boxVerts);
		boxCount = Draw_AddLine2D(-w, top, -w, bottom, &color, 1, boxCount, 681, boxVerts);
	}
	if (lineCount)
		re.AddLines(lineCount / 2, width, lineVerts);
	lineCount = 0;
	if (boxCount)
		re.AddLines(boxCount / 2, 1, boxVerts);
	boxCount = 0;

	re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], &color);
	for (brush = selected_brushes.next; brush != &selected_brushes; brush = brush->next)
	{
		if (brush->def->mins[0] < z.origin[0] && brush->def->maxs[0] > z.origin[0]
			&& brush->def->mins[1] < z.origin[1] && brush->def->maxs[1] > z.origin[1])
		{
			if (Brush_Ray(orgTop, dirDown, brush, &top, NULL))
			{
				top = 131072.0f - top;
				if (Brush_Ray(orgBottom, dirUp, brush, &bottom, NULL))
				{
				bottom -= 131072.0f;
#line 382
				assert( brush->owner );
				assert( brush->owner->def );
				assert( brush->owner->def == brush->def->owner );
				assert( brush->owner->def->eclass );
				brushColor[0] = brush->owner->def->eclass->color[0];
				brushColor[1] = brush->owner->def->eclass->color[1];
				brushColor[2] = brush->owner->def->eclass->color[2];
				brushColor[3] = brush->owner->def->eclass->color[3];
				Brush_GetEntityLineColor(brush->def, brushColor, brushColor);
				re.ColorToBytes(brushColor, &lineColor);
				lineCount = Draw_AddLine2D(0, bottom, 0, top, &lineColor, width, lineCount, 681, lineVerts);
				}
			}
		}
		top = brush->def->maxs[2];
		bottom = brush->def->mins[2];
		boxCount = Draw_AddLine2D(-w, bottom, w, bottom, &color, 1, boxCount, 681, boxVerts);
		boxCount = Draw_AddLine2D(w, bottom, w, top, &color, 1, boxCount, 681, boxVerts);
		boxCount = Draw_AddLine2D(w, top, -w, top, &color, 1, boxCount, 681, boxVerts);
		boxCount = Draw_AddLine2D(-w, top, -w, bottom, &color, 1, boxCount, 681, boxVerts);
	}
	if (lineCount)
		re.AddLines(lineCount / 2, width, lineVerts);
	if (boxCount)
		re.AddLines(boxCount / 2, 1, boxVerts);
	ZDrawCameraIcon();
}
