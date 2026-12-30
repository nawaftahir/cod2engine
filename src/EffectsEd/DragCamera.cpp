// original file name unknown
#include "stdafx.h"
#include "../src/universal/com_math.h"
#include "EffectsEdShared.h"
#include <string>
#include "../src/EffectsCore/FxTemplate.h"
#include "../src/EffectsCore/CEffectSegment.h"
#include "EffectsEdListView.h"
#include "MainFrm.h"
#include <stdarg.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

#include "GfxInterface.h"

static int s_dragStartY = 0;
static int s_dragStartX = 0;
static bool s_dragging = false;

void Drag_Begin(UINT nFlags, int x, int y)
{
	s_dragStartX = x;
	s_dragStartY = y;
	s_dragging = true;
}

static void Drag_PanCamera(float dx, float dy) // original name unknown
{
	AppVars.camOffset[0] += dx * 0.4f;
	AppVars.camOffset[1] += dy * 0.4f;
}

static void Drag_ZoomCamera(float dz) // original name unknown
{
	AppVars.camOffset[2] += dz * 0.4f;
}

static void Drag_RotateCamera(float dx, float dy) // original name unknown
{
	AppVars.camAngles[1] += dx * 0.5f;
	AppVars.camAngles[0] += dy * 0.5f;
	while (AppVars.camAngles[1] > 360.0f)
		AppVars.camAngles[1] -= 360.0f;
	while (AppVars.camAngles[1] < -360.0f)
		AppVars.camAngles[1] += 360.0f;
	while (AppVars.camAngles[0] > 360.0f)
		AppVars.camAngles[0] -= 360.0f;
	while (AppVars.camAngles[0] < -360.0f)
		AppVars.camAngles[0] += 360.0f;
}

static void Drag_RollCamera(float dx) // original name unknown
{
	AppVars.camAngles[2] += dx * 0.5f;
	while (AppVars.camAngles[2] > 365.0f)
		AppVars.camAngles[2] -= 370.0f;
	while (AppVars.camAngles[2] < -365.0f)
		AppVars.camAngles[2] += 370.0f;
}

static bool Drag_MoveSpawnOrigin(UINT nFlags, float dx, float dy) // original name unknown
{
	float axis[3][3];
	float origin[3];

	Gfx_GetCameraAxis(axis);
	GetEffectPlay()->GetSpawnOrigin(&origin[0], &origin[1], &origin[2]);
	if (nFlags & MK_LBUTTON)
	{
		VectorMA(origin, dx * 0.4f, axis[1], origin);
		VectorMA(origin, dy * 0.4f, axis[2], origin);
	}
	else if (nFlags & MK_RBUTTON)
	{
		VectorMA(origin, dy * 0.4f, axis[0], origin);
	}
	GetEffectPlay()->SetSpawnOrigin(origin[0], origin[1], origin[2]);
	return true;
}

static bool Drag_MoveCamera(UINT nFlags, float dx, float dy) // original name unknown
{
	bool alt = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
	bool keyZ = (GetAsyncKeyState('Z') & 0x8000) != 0;

	if (nFlags & MK_LBUTTON)
	{
		if (keyZ)
			Drag_RollCamera(dx);
		else if (alt || (nFlags & MK_RBUTTON))
			Drag_PanCamera(dx, dy);
		else
			Drag_RotateCamera(dx, dy);
		return true;
	}
	if (nFlags & MK_RBUTTON)
		Drag_ZoomCamera(dy);
	return true;
}

bool Drag_Update(UINT nFlags, CPoint point) // original name unknown
{
	if (!s_dragging)
		return false;
	if (point.x == s_dragStartX && point.y == s_dragStartY)
		return false;
	if (!nFlags)
		return false;
	float dx = (float)(s_dragStartX - point.x);
	float dy = (float)(s_dragStartY - point.y);
	bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
	if (ctrl)
		return Drag_MoveSpawnOrigin(nFlags, dx, dy);
	return Drag_MoveCamera(nFlags, dx, dy);
}

void Drag_End(UINT nFlags, int x, int y) // original name unknown
{
	s_dragging = false;
}

void Editor_SegmentAdded(CEffectSegment *seg, bool select) // original name unknown
{
	gpListView->SegmentAdded(seg, select);
}

void Editor_SegmentRemoved(CEffectSegment *seg) // original name unknown
{
	gpListView->SegmentRemoved(seg);
}

void Editor_SetStatusCounts(int active, int scheduled, int visible) // original name unknown
{
	((MainFrame *)AfxGetApp()->m_pMainWnd)->SetStatusCounts(active, scheduled, visible);
}
