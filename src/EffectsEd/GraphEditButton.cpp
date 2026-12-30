#include "stdafx.h"

#include <math.h>

#include "../src/universal/assertive.h"
#include "EffectsEdRegistry.h"
#include "generic_stuff.h"
#include "GraphEditButton.h"

static NMHDR s_notify;

IMPLEMENT_DYNCREATE(GraphEditButton, CButton)

BEGIN_MESSAGE_MAP(GraphEditButton, CButton)
	ON_WM_CREATE()
	ON_WM_PAINT()
	ON_WM_RBUTTONDOWN()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_MOUSEMOVE()
	ON_WM_SIZE()
	ON_WM_KEYDOWN()
	ON_WM_KILLFOCUS()
	ON_COMMAND(1, OnRed)
	ON_COMMAND(2, OnGreen)
	ON_COMMAND(3, OnBlue)
	ON_COMMAND(4, OnClear)
	ON_COMMAND(5, OnPickColor)
	ON_COMMAND(6, OnGraph1)
	ON_COMMAND(7, OnGraph2)
	ON_COMMAND(8, OnGraph3)
	ON_COMMAND(9, OnGraph4)
	ON_COMMAND(10, OnGraph5)
	ON_COMMAND(11, OnGraph6)
	ON_COMMAND(12, OnSetKnotToZero)
END_MESSAGE_MAP()

GraphEditButton::GraphEditButton()
{
}

void GraphEditButton::CreateDrawObjects() // original name unknown
{
	m_gridPen8.CreatePen(PS_SOLID, 1, RGB(0xef, 0xff, 0xef));
	m_gridPen4.CreatePen(PS_SOLID, 1, RGB(0xdf, 0xef, 0xdf));
	m_borderPen.CreatePen(PS_SOLID, 3, RGB(0xa0, 0xb4, 0xa0));
	m_dimPen.CreatePen(PS_DOT, 1, RGB(0xbf, 0xbf, 0xbf));
	m_curvePen.CreatePen(PS_SOLID, 1, RGB(0x00, 0x00, 0x80));
	m_channelPen[0].CreatePen(PS_SOLID, 1, RGB(0xff, 0x00, 0x00));
	m_channelPen[1].CreatePen(PS_SOLID, 1, RGB(0x00, 0xff, 0x00));
	m_channelPen[2].CreatePen(PS_SOLID, 1, RGB(0x00, 0x00, 0xff));
	m_channelLightPen[0].CreatePen(PS_SOLID, 1, RGB(0xff, 0xc0, 0xc0));
	m_channelLightPen[1].CreatePen(PS_SOLID, 1, RGB(0xc0, 0xff, 0xc0));
	m_channelLightPen[2].CreatePen(PS_SOLID, 1, RGB(0xc0, 0xc0, 0xff));
	m_channelDimPen[0].CreatePen(PS_DOT, 1, RGB(0xff, 0xc0, 0xc0));
	m_channelDimPen[1].CreatePen(PS_DOT, 1, RGB(0xc0, 0xff, 0xc0));
	m_channelDimPen[2].CreatePen(PS_DOT, 1, RGB(0xc0, 0xc0, 0xff));
	m_nullBrush.CreateStockObject(NULL_BRUSH);
	m_backBrush.CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
	m_moveCursor = AfxGetApp()->LoadStandardCursor(IDC_SIZEALL);
	m_crossCursor = AfxGetApp()->LoadStandardCursor(IDC_CROSS);
}

GraphEditButton::~GraphEditButton()
{
	int subGraphIndex;

#line 162
	assert(this->subGraphs);
	for (subGraphIndex = 0; subGraphIndex < this->subGraphCount; subGraphIndex++)
	{

		assert(this->subGraphs[subGraphIndex].knots);
		delete[] this->subGraphs[subGraphIndex].knots;
	}
	delete[] this->subGraphs;
}



int GraphEditButton::GetSubGraphCount() // original name unknown
{
	assertMsg((this->subGraphCount > 0), "(this->subGraphCount) = %i", this->subGraphCount);
	return this->subGraphCount;
}



GraphSubGraph *GraphEditButton::GetCurrentSubGraph() // original name unknown
{
	GraphSubGraph *subGraph;

	assert(this->subGraphs);
	assertMsg((this->subGraphCount > 0), "(this->subGraphCount) = %i", this->subGraphCount);
	assertMsg((this->currentSubGraphIndex >= 0), "(this->currentSubGraphIndex) = %i", this->currentSubGraphIndex);
	assertMsg((this->currentSubGraphIndex < this->subGraphCount), "(this->currentSubGraphIndex) = %i", this->currentSubGraphIndex);
	if (this->dual)
	{
		if (this->graphType == GT_SCALAR || this->graphType == GT_COLOR)
		{
			assertMsg((this->subGraphCount == 2), "(this->subGraphCount) = %i", this->subGraphCount);
		} else if (this->graphType == GT_VECTOR) {
			assertMsg((this->subGraphCount == 6), "(this->subGraphCount) = %i", this->subGraphCount);
		} else {
			assertFailMsg(0, "Unhandled case\n");
		}
	}
	else
	{
		if (this->graphType == GT_SCALAR || this->graphType == GT_COLOR) {
			assertMsg((this->currentSubGraphIndex == 0), "(this->currentSubGraphIndex) = %i", this->currentSubGraphIndex);
			assertMsg((this->subGraphCount == 1), "(this->currentSubGraphIndex) = %i", this->currentSubGraphIndex);
		} else if (this->graphType == GT_VECTOR) {

			assertMsg((this->subGraphCount == 3), "(this->currentSubGraphIndex) = %i", this->currentSubGraphIndex);
		} else {
			assertFailMsg(0, "Unhandled case\n");

		}
	}
	subGraph = &this->subGraphs[this->currentSubGraphIndex];
	iassert(subGraph);
	return subGraph;
}

void GraphEditButton::SetCurrentSubGraph(int subGraphIndex) // original name unknown
{


	assertMsg((subGraphIndex >= 0), "(subGraphIndex) = %i", subGraphIndex);
	assertMsg((subGraphIndex < this->subGraphCount), "(subGraphIndex) = %i", subGraphIndex);
	this->currentSubGraphIndex = subGraphIndex;
}


int GraphEditButton::FindKnotAtPoint(POINT *pos) // original name unknown
{
	GraphSubGraph *subGraph;
	int knotId;
	int step;
	int other;

	subGraph = GetCurrentSubGraph();
	assert(pos);
	assert(subGraph);
	for (knotId = 0; knotId != subGraph->knotCount; knotId++)
	{
		if (abs(pos->x - subGraph->knots[knotId].screen[this->channel].x) <= subGraph->knotRadius)
		{
			if (this->graphType == GT_COLOR)
			{
				for (step = 0; step != 3; step++)
				{
					other = (step + 1 + this->channel) % 3;
					if (abs(pos->y - subGraph->knots[knotId].screen[other].y) <= subGraph->knotRadius)
						this->channel = other;
				}
			}
			return knotId;
		}
	}
	return INVALID_KNOT_ID;
}



void GraphEditButton::UpdateKnotScreenPos(int knotId, GraphSubGraph *subGraph) // original name unknown
{
	int dim;
	float x;
	float y;

#line 267
	assert(subGraph);
	assert(knotId >= 0 && knotId < subGraph->knotCount);
	subGraph->knots[knotId].visible = true;
	for (dim = 0; dim < 3; dim++)
	{
		if (ClampToGraph(subGraph->knots[knotId].time, subGraph->knots[knotId].value[dim], &x, &y))
		{
			subGraph->knots[knotId].screen[dim].x = (int)(x * (this->width - subGraph->knotRadius * 2.0f) + subGraph->knotRadius);
			subGraph->knots[knotId].screen[dim].y = (int)((1.0f - y) * (this->height - subGraph->knotRadius * 2.0f) + subGraph->knotRadius);
		}
		else
		{
			subGraph->knots[knotId].visible = false;
		}
	}
}
void GraphEditButton::UpdateLayout(GraphSubGraph *subGraph) // original name unknown
{
	int knotId;

#line 288
	assert(subGraph);
	GetWindowRect(&m_rect);
	this->width = m_rect.right - m_rect.left;
	this->height = m_rect.bottom - m_rect.top;
	if (this->graphType == GT_COLOR)
		this->height -= 16;
	for (knotId = 0; knotId != subGraph->knotCount; knotId++)
		UpdateKnotScreenPos(knotId, subGraph);
}

void GraphEditButton::RemoveKnot(int knotRemoveId) // original name unknown
{
	GraphSubGraph *subGraph;
	int knotId;

	subGraph = GetCurrentSubGraph();
#line 318
	assert(subGraph);
	assert(knotRemoveId >= 0 && knotRemoveId < subGraph->knotCount);
	assert(!this->IsEndKnot( knotRemoveId ));

	assert(this->dragging == INVALID_KNOT_ID);
	if (knotRemoveId == this->selected)
		this->selected--;
	for (knotId = knotRemoveId; knotId != subGraph->knotCount - 1; knotId++)
		subGraph->knots[knotId] = subGraph->knots[knotId + 1];
	subGraph->knotCount--;
}

void GraphEditButton::RemoveHiddenKnots() // original name unknown
{
	GraphSubGraph *subGraph;
	int knotId;

	subGraph = GetCurrentSubGraph();
#line 339
	assert(subGraph);
	knotId = 0;
	while (knotId != subGraph->knotCount)
	{

		assert(knotId < subGraph->knotCount);
		if (!subGraph->knots[knotId].visible)
			RemoveKnot(knotId);
		else
			knotId++;
	}
}
float GraphEditButton::ClampValue(float value, float min, float max) // original name unknown
{
	if (value > max) return max;
	if (value < min) return min;
	return value;
}
bool GraphEditButton::ClampToGraph(float x, float y, float *outX, float *outY) // original name unknown
{
	if (y > 1.0 || y < 0.0)
		return false;
	if (outY)
		*outY = ClampValue(y, 0.0f, 1.0f);
	if (outX)
		*outX = ClampValue(x, 0.0f, 1.0f);
	return true;
}


void GraphEditButton::PointToGraph(POINT *point, float *outX, float *outY) // original name unknown
{
	GraphSubGraph *subGraph;
	subGraph = GetCurrentSubGraph();
	assert(subGraph);
	assert(point);
	if (outX)
		*outX = (float)point->x / (float)(this->width - subGraph->knotRadius * 2);
	if (outY)
		*outY = 1.0f - (float)point->y / (float)(this->height - subGraph->knotRadius * 2);
}



int GraphEditButton::FindLeftKnot(float x) // original name unknown
{
	GraphSubGraph *subGraph;
	int knotId;

	subGraph = GetCurrentSubGraph();
	assert(subGraph);
	x = ClampValue(x, 0.0f, 1.0f);

	for (knotId = 1; knotId != subGraph->knotCount; knotId++)
	{
		if (subGraph->knots[knotId].time >= x)
			return knotId - 1;
	}
	assert(false);
	return 0;
}

bool GraphEditButton::InsertKnot(int leftKnotId, float domain, const float *range, int dimensions) // original name unknown
{
	GraphSubGraph *subGraph;
	GraphKnot *knot;
	int knotId;
	int dim;

	subGraph = GetCurrentSubGraph();
#line 412
	assert(subGraph);
	assert(leftKnotId == 0 || !IsEndKnot( leftKnotId ));
	assert(dimensions >= 0 && dimensions <= 3);
	if (subGraph->knotCount == subGraph->knotMax)
		return false;
	for (knotId = subGraph->knotCount; knotId != leftKnotId; knotId--)
		subGraph->knots[knotId] = subGraph->knots[knotId - 1];
	subGraph->knotCount++;
	knot = &subGraph->knots[leftKnotId + 1];
	knot->time = domain;
	for (dim = 0; dim != 3; dim++)
		knot->value[dim] = range[dim % dimensions];
	return true;
}

void GraphEditButton::OnLButtonDblClk(UINT nFlags, CPoint point)
{
}

void GraphEditButton::AppendGraphMenu(CMenu *menu) // original name unknown
{
	extern const char *g_axisNames[2][3];

	const char *const *names;
	int item;

#line 456
	assert(menu);
	if (this->graphType == GT_VECTOR)
	{
		menu->AppendMenu(MF_SEPARATOR);
		names = this->m_relativeToAxis ? g_axisNames[1] : g_axisNames[0];


		for (item = 0; item < 3; item++)
			menu->AppendMenu(MF_STRING, item + 6, va("&Graph 1: %s", names[item % 3]));
		if (this->dual)
		{
			for (item = 3; item < 6; item++)
				menu->AppendMenu(MF_STRING, item + 6, va("&Graph 2: %s", names[item % 3]));
		}
	}
	else if (this->dual)
	{
		menu->AppendMenu(MF_SEPARATOR);
		menu->AppendMenu(MF_STRING, 6, "&Graph 1");
		menu->AppendMenu(MF_STRING, 7, "&Graph 2");
	}
	for (item = 0; item < 6; item++)
		menu->CheckMenuItem(item + 6, this->currentSubGraphIndex == item ? MF_CHECKED : MF_UNCHECKED);
}


#pragma auto_inline(off)
void GraphEditButton::BeginDrag(int knotId) { // original name unknown
	this->dragging = knotId;
	this->selected = knotId;
	::SetCursor(m_moveCursor);
	SetCapture();
	InvalidateRect(NULL);
}
#pragma auto_inline(on)

void GraphEditButton::SwapKnots(int knot0, int knot1) // original name unknown
{
	GraphSubGraph *subGraph;
	GraphKnot temp;

	subGraph = GetCurrentSubGraph();
#line 606
	assert(subGraph);
	assert(knot0 >= 0 && knot0 < subGraph->knotCount);
	assert(knot1 >= 0 && knot1 < subGraph->knotCount);
	GraphKnot *a = &subGraph->knots[knot0];
	GraphKnot *b = &subGraph->knots[knot1];
	temp = *a;
	*a = *b;
	*b = temp;
}

void GraphEditButton::NotifyParent() // original name unknown
{
	s_notify.hwndFrom = m_hWnd;
	s_notify.code = 1;
	s_notify.idFrom = 0;
	GetParent()->SendMessage(WM_NOTIFY, 0, (LPARAM)&s_notify);
}

void GraphEditButton::OnMouseMove(UINT nFlags, CPoint point)
{
	GraphSubGraph *subGraph;
	GraphKnot *knot;
	float x;
	float y;
	float time;

	subGraph = GetCurrentSubGraph();
#line 626
	assert(subGraph);
	if (this->dragging == INVALID_KNOT_ID)
	{
		if (FindKnotAtPoint(&point) != INVALID_KNOT_ID)
			::SetCursor(m_moveCursor);
		else
			::SetCursor(m_crossCursor);
		return;
	}


	assert(this->selected == this->dragging);
	knot = &subGraph->knots[this->dragging];
	PointToGraph(&point, &x, &y);
	if (y > 1.0f && y < 1.4f)
		y = 1.0f;
	else if (y < 0.0f && y > -0.4f)
		y = 0.0f;
	time = ClampValue(x, 0.0f, 1.0f);
	if (IsEndKnot(this->dragging))
		knot->value[this->channel] = ClampValue(y, 0.0f, 1.0f);
	else
	{
		bool a = IsNearOrBelow(time, subGraph->knots[this->dragging - 1].time);
		bool b = IsNearOrBelow(subGraph->knots[this->dragging + 1].time, time);
		if (!a && !b) knot->time = time;
		knot->value[this->channel] = y; }
	InvalidateRect(NULL);
}
void GraphEditButton::EndDrag() // original name unknown
{
	if (this->dragging != INVALID_KNOT_ID)
	{
		this->dragging = INVALID_KNOT_ID;
		ReleaseCapture();
		RemoveHiddenKnots();
		InvalidateRect(NULL);
		NotifyParent();
	}
}
void GraphEditButton::OnLButtonUp(UINT nFlags, CPoint point) { EndDrag(); }
void GraphEditButton::OnPaint()
{
	PAINTSTRUCT ps;
	BOOL enabled = IsWindowEnabled();
	GraphSubGraph *subGraph = GetCurrentSubGraph();
	int subGraphIndex;
	for (subGraphIndex = 0; subGraphIndex < this->subGraphCount; subGraphIndex++)
		UpdateLayout(&this->subGraphs[subGraphIndex]);
	CDC *dc = BeginPaint(&ps);
	dc->SelectObject(&m_backBrush);
	dc->SelectStockObject(WHITE_BRUSH);
	dc->SelectStockObject(BLACK_PEN);
	dc->Rectangle(&ps.rcPaint);
	if (this->graphType == GT_COLOR)
		DrawColorBar(dc);
	DrawGrid(dc);
	DrawBorder(dc);
	for (subGraphIndex = 0; subGraphIndex < this->subGraphCount; subGraphIndex++)
		if (subGraphIndex != this->currentSubGraphIndex)
			DrawCurve(dc, FALSE, &this->subGraphs[subGraphIndex]);
	for (subGraphIndex = 0; subGraphIndex < this->subGraphCount; subGraphIndex++)
		if (subGraphIndex == this->currentSubGraphIndex)
			DrawCurve(dc, enabled, &this->subGraphs[subGraphIndex]);
	if (enabled)
		dc->SelectStockObject(BLACK_PEN);
	else
		dc->SelectObject(&m_dimPen);
	dc->SelectStockObject(WHITE_BRUSH);
	DrawKnots(dc, subGraph);
	if (this->selected != INVALID_KNOT_ID)
		DrawSelectedKnot(dc, subGraph);
	EndPaint(&ps);
}
void GraphEditButton::DrawColorBar(CDC *dc) // original name unknown
{
	int prev = 0;
	TRIVERTEX vertex[2];
	GRADIENT_RECT rect;
	int knotId;
	GraphSubGraph *subGraph = GetCurrentSubGraph();
#line 710
	assert(subGraph);
	assert(dc);
	vertex[0].y = this->height;
	vertex[1].y = vertex[0].y + 15;
	vertex[0].Alpha = 0xffff;
	vertex[1].Alpha = 0xffff;
	rect.UpperLeft = 0;
	rect.LowerRight = 1;
	for (knotId = 1; knotId != subGraph->knotCount; knotId++)
	{
		if (subGraph->knots[knotId].visible)
		{
			vertex[0].x = subGraph->knots[prev].screen[this->channel].x;
			vertex[0].Red = (COLOR16)(int)(subGraph->knots[prev].value[0] * 65535.0f);
			vertex[0].Green = (COLOR16)(int)(subGraph->knots[prev].value[1] * 65535.0f);
			vertex[0].Blue = (COLOR16)(int)(subGraph->knots[prev].value[2] * 65535.0f);
			vertex[1].x = subGraph->knots[knotId].screen[this->channel].x;
			vertex[1].Red = (COLOR16)(int)(subGraph->knots[knotId].value[0] * 65535.0f);
			vertex[1].Green = (COLOR16)(int)(subGraph->knots[knotId].value[1] * 65535.0f);
			vertex[1].Blue = (COLOR16)(int)(subGraph->knots[knotId].value[2] * 65535.0f);
			prev = knotId;
			dc->GradientFill(vertex, 2, &rect, 1, GRADIENT_FILL_RECT_H);
		}
	}
}

void GraphEditButton::DrawLine(CDC *dc, int x0, int y0, int x1, int y1) // original name unknown
{
#line 745
	assert(dc);
	dc->MoveTo(x0, y0);
	dc->LineTo(x1, y1);
}

void GraphEditButton::DrawBorder(CDC *dc) // original name unknown
{
#line 756
	assert(dc);
	dc->SelectObject(&m_borderPen);
	DrawLine(dc, 1, 1, 1, this->height - 1);
	int right = this->width - 1;
	int y = this->centered ? this->height / 2 : this->height - 1;
	DrawLine(dc, 1, y, right, y);
}

void GraphEditButton::DrawGrid(CDC *dc) // original name unknown
{
	int line;

#line 785
	assert(dc);
	dc->SelectObject(&m_gridPen8);
	for (line = 1; line != 8; line++)
	{
		int y = (this->height * line) >> 3; DrawLine(dc, 1, y, this->width - 1, y);
		int x = (this->width * line) >> 3; DrawLine(dc, x, 1, x, this->height - 1);
	}
	dc->SelectObject(&m_gridPen4);
	for (line = 1; line != 4; line++)
	{
		int y = (this->height * line) >> 2; DrawLine(dc, 1, y, this->width - 1, y);
		int x = (this->width * line) >> 2; DrawLine(dc, x, 1, x, this->height - 1);
	}
}

void GraphEditButton::DrawCurve(CDC *dc, BOOL enabled, GraphSubGraph *subGraph) // original name unknown
{
	int step;
	int dim;
	int knotId;

#line 815
	assert(dc);
	assert(subGraph);
	if (this->graphType != GT_COLOR)
	{
		if (enabled)
			dc->SelectObject(&m_curvePen);
		else
			dc->SelectObject(&m_dimPen);
		dc->MoveTo(subGraph->knots[0].screen[0]);
		for (knotId = 1; knotId != subGraph->knotCount; knotId++)
		{
			if (subGraph->knots[knotId].visible)
				dc->LineTo(subGraph->knots[knotId].screen[0]);
		}
	}
	else
	{
		for (step = 0; step != 3; step++)
		{
			dim = (this->channel + 1 + step) % 3;
			if (!enabled)
				dc->SelectObject(&m_channelDimPen[dim]);
			else if (dim == this->channel)
				dc->SelectObject(&m_channelPen[dim]);
			else
				dc->SelectObject(&m_channelLightPen[dim]);
			dc->MoveTo(subGraph->knots[0].screen[dim].x, subGraph->knots[0].screen[dim].y + dim);
			for (knotId = 1; knotId != subGraph->knotCount; knotId++)
			{
				if (subGraph->knots[knotId].visible)
					dc->LineTo(subGraph->knots[knotId].screen[dim].x, subGraph->knots[knotId].screen[dim].y + dim);
			}
		}
	}

}



void GraphEditButton::DrawKnots(CDC *dc, GraphSubGraph *subGraph) // original name unknown
{
	int step;
	int dim;
	int knotId;
	int x;
	int y;

#line 861
	assert(dc);
	assert(subGraph);
	if (this->graphType != GT_COLOR)
	{
		for (knotId = 0; knotId != subGraph->knotCount; knotId++)
		{
			x = subGraph->knots[knotId].screen[this->channel].x;
			y = subGraph->knots[knotId].screen[this->channel].y;
			if (subGraph->knots[knotId].visible)
				dc->Rectangle(x - subGraph->knotRadius, y - subGraph->knotRadius, x + subGraph->knotRadius, y + subGraph->knotRadius);
		}
	}
	else
	{
		for (step = 0; step != 3; step++)
		{
			dim = (step + this->channel + 1) % 3;
			for (knotId = 0; knotId != subGraph->knotCount; knotId++)
			{
				x = subGraph->knots[knotId].screen[dim].x;
				y = subGraph->knots[knotId].screen[dim].y;
				if (subGraph->knots[knotId].visible)
					dc->Rectangle(x - subGraph->knotRadius, y - subGraph->knotRadius, x + subGraph->knotRadius, y + subGraph->knotRadius);
			}
		}
	}

}

void GraphEditButton::DrawSelectedKnot(CDC *dc, GraphSubGraph *subGraph) // original name unknown
{
	int x;
	int y;

#line 898
	assert(dc);
	assert(subGraph);
	dc->SelectStockObject(BLACK_BRUSH);
	x = subGraph->knots[this->selected].screen[this->channel].x;
	y = subGraph->knots[this->selected].screen[this->channel].y;
	if (subGraph->knots[this->selected].visible)
		dc->Rectangle(x - subGraph->knotRadius, y - subGraph->knotRadius, x + subGraph->knotRadius, y + subGraph->knotRadius);
}

bool GraphEditButton::IsEndKnot(int knotId)
{
	GraphSubGraph *subGraph;

	subGraph = GetCurrentSubGraph();
#line 969
	assert(subGraph);
	assert(knotId >= 0 && knotId < subGraph->knotCount);
	return knotId == 0 || knotId == subGraph->knotCount - 1;
}

void GraphEditButton::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if (this->dragging == INVALID_KNOT_ID && nChar == VK_DELETE)
	{
		if (this->selected != INVALID_KNOT_ID && !IsEndKnot(this->selected))
		{
			RemoveKnot(this->selected);
			InvalidateRect(NULL);
			return;
		}
		MessageBeep(0xffffffff);
	}
}

void GraphEditButton::OnKillFocus(CWnd *pNewWnd)
{
	EndDrag();
	this->selected = INVALID_KNOT_ID;
	InvalidateRect(NULL);
}

bool GraphEditButton::SetKnot(float domain, const float *rangeValues, int dimensions) // original name unknown
{
	GraphSubGraph *subGraph;
	int knotId;
	int dim;

	subGraph = GetCurrentSubGraph();
#line 1010
	assert(subGraph);
	assert(rangeValues);
	assert(dimensions >= 0 && dimensions <= 3);
	for (knotId = 0; knotId != subGraph->knotCount; knotId++)
	{
		if (fabsf(subGraph->knots[knotId].time - domain) < 0.0125f)
		{
			for (dim = 0; dim != 3; dim++)
				subGraph->knots[knotId].value[dim] = rangeValues[dim % dimensions];
			if (m_hWnd)
				InvalidateRect(NULL);
			return true;
		}
	}
	if (InsertKnot(FindLeftKnot(domain), domain, rangeValues, dimensions))
	{
		if (m_hWnd)
			InvalidateRect(NULL);
		return true;
	}
	return false;
}

void GraphEditButton::ResetGraph() // original name unknown
{
	int current;
	int subGraphIndex;

	current = this->currentSubGraphIndex;
	for (subGraphIndex = 0; subGraphIndex < this->subGraphCount; subGraphIndex++)
	{
		SetCurrentSubGraph(subGraphIndex);
		ResetSubGraph();
	}
	SetCurrentSubGraph(current);
}

void GraphEditButton::ResetSubGraph() // original name unknown
{
	GraphSubGraph *subGraph;
	float startValue;
	float endValue;
	int dim;

	subGraph = GetCurrentSubGraph();
#line 1059
	assert(subGraph);
	subGraph->knotCount = 2;
	subGraph->knots[0].time = 0.0f;
	subGraph->knots[1].time = 1.0f;
	if (this->centered)
	{
		startValue = 0.5f;
		endValue = 0.5f;
	}
	else
	{
		startValue = 1.0f;
		endValue = 0.0f;
	}
	for (dim = 0; dim != 3; dim++)
	{
		subGraph->knots[0].value[dim] = startValue;
		subGraph->knots[1].value[dim] = endValue;
	}
	this->dragging = INVALID_KNOT_ID;
	this->selected = INVALID_KNOT_ID;
	if (m_hWnd)
		InvalidateRect(NULL);
}

int GraphEditButton::GetKnots(float *knotTupleReplyBuffer, int dimensions, int maxKnotTupleCount, int firstKnotIndex) // original name unknown
{
	GraphSubGraph *subGraph;
	int knotTupleCount;
	int dim;

	subGraph = GetCurrentSubGraph();
#line 1098
	assert(subGraph);

	assert(firstKnotIndex >= 0 && firstKnotIndex < subGraph->knotCount);
	assert(dimensions >= 0 && dimensions <= 3);
	assert(maxKnotTupleCount >= 0);
	assert(knotTupleReplyBuffer);
	int stride = dimensions + 1;
	for (knotTupleCount = 0; firstKnotIndex + knotTupleCount != subGraph->knotCount; knotTupleCount++)
	{
		if (knotTupleCount == maxKnotTupleCount)
			return knotTupleCount;
		knotTupleReplyBuffer[knotTupleCount * stride] = subGraph->knots[firstKnotIndex + knotTupleCount].time;
		for (dim = 0; dim != dimensions; dim++)
			knotTupleReplyBuffer[knotTupleCount * stride + dim + 1] = subGraph->knots[firstKnotIndex + knotTupleCount].value[dim];
	}
	return knotTupleCount;
}


void GraphEditButton::GetKnot(float *domainReply, float *rangeReply, int knotIndex, int dimensions) // original name unknown
{
	GraphSubGraph *subGraph;
	int dim;

	subGraph = GetCurrentSubGraph();
	assert(subGraph);
	assert(dimensions >= 0 && dimensions <= 3);
	assert(domainReply);
	assert(rangeReply);
	assert(knotIndex >= 0 && knotIndex < subGraph->knotCount);
	*domainReply = subGraph->knots[knotIndex].time;
	for (dim = 0; dim != dimensions; dim++)
		rangeReply[dim] = subGraph->knots[knotIndex].value[dim];
}


int GraphEditButton::GetKnotCount() // original name unknown
{
	GraphSubGraph *subGraph;

	subGraph = GetCurrentSubGraph();
	assert(subGraph);
	return subGraph->knotCount;
}

bool GraphEditButton::IsNear(float a, float b) { return fabsf(a - b) < 0.0125f; } // original name unknown
bool GraphEditButton::IsNearOrBelow(float a, float b) { return a - b < 0.0125f; }

void GraphEditButton::OnClear()
{
	if (MessageBox("Are you sure you want to clear all knots from this graph?", "Confirmation", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
	{
		EndDrag();
		ResetSubGraph();
		InvalidateRect(NULL);
		NotifyParent();
	}
}


void GraphEditButton::SetChannel(int channel) // original name unknown
{
#line 1177
	assert(this->graphType == GT_COLOR);
	EndDrag();
	this->channel = channel;
	InvalidateRect(NULL);
	NotifyParent();
}
void GraphEditButton::OnRed() // original name unknown
{
	SetChannel(0);
}

void GraphEditButton::OnGreen() // original name unknown
{
	SetChannel(1);
}

void GraphEditButton::OnBlue() // original name unknown
{
	SetChannel(2);
}

void GraphEditButton::PickKnotColor(int knotId) // original name unknown
{
	GraphSubGraph *subGraph;
	GraphKnot *knot;
	COLORREF customColors[16];
	COLORREF color;

	subGraph = GetCurrentSubGraph();
#line 1212
	assert(subGraph);
	assert(this->graphType == GT_COLOR);
	knot = &subGraph->knots[knotId];
	color = RGB((int)(knot->value[0] * 255.0f), (int)(knot->value[1] * 255.0f), (int)(knot->value[2] * 255.0f)); CColorDialog colorDialog(color, CC_FULLOPEN | CC_RGBINIT);
	LoadCustomColors(customColors);
	SetCustomColors(customColors, &colorDialog);
	if (colorDialog.DoModal() == IDOK)
	{
		color = colorDialog.GetColor();
		knot->value[0] = (float)GetRValue(color) * (1.0f / 255.0f);
		knot->value[1] = (float)GetGValue(color) * (1.0f / 255.0f);
		knot->value[2] = (float)GetBValue(color) * (1.0f / 255.0f);
	}
	SaveCustomColors(customColors);
	InvalidateRect(NULL);
	NotifyParent();
}



void GraphEditButton::OnPickColor() // original name unknown
{
#line 1237
	assert(this->graphType == GT_COLOR);
	if (this->selected != INVALID_KNOT_ID)
		PickKnotColor(this->selected);
}

void GraphEditButton::OnGraph1() // original name unknown
{
	SetCurrentSubGraph(0);
	InvalidateRect(NULL);
}

void GraphEditButton::OnGraph2() // original name unknown
{
	SetCurrentSubGraph(1);
	InvalidateRect(NULL);
}

void GraphEditButton::OnGraph3() // original name unknown
{
	SetCurrentSubGraph(2);
	InvalidateRect(NULL);
}

void GraphEditButton::OnGraph4() // original name unknown
{
	SetCurrentSubGraph(3);
	InvalidateRect(NULL);
}

void GraphEditButton::OnGraph5() // original name unknown
{
	SetCurrentSubGraph(4);
	InvalidateRect(NULL);
}

void GraphEditButton::OnGraph6() // original name unknown
{
	SetCurrentSubGraph(5);
	InvalidateRect(NULL);
}

void GraphEditButton::OnSetKnotToZero() // original name unknown
{
	GraphSubGraph *subGraph;

	subGraph = GetCurrentSubGraph();
#line 1289
	assert(this->selected != INVALID_KNOT_ID);
	assert(subGraph);
	EndDrag();
	if (this->centered)
		subGraph->knots[this->selected].value[this->channel] = 0.5f;
	else
		subGraph->knots[this->selected].value[this->channel] = 0.0f;
	InvalidateRect(NULL);
	NotifyParent();
}

void GraphEditButton::InitGraph(int graphType, bool dual, bool centered) // original name unknown
{
	int count;
	int subGraphIndex;

	CreateDrawObjects();
	this->centered = centered;
	this->dual = dual;
	this->graphType = graphType;
	this->m_relativeToAxis = false;
	count = dual ? 2 : 1;
	if (graphType == GT_VECTOR)
		count *= 3;
	this->subGraphCount = count;
	this->subGraphs = new GraphSubGraph[count];
	for (subGraphIndex = 0; subGraphIndex < count; subGraphIndex++)
	{
		GraphSubGraph *subGraph = &this->subGraphs[subGraphIndex];
		subGraph->knots = new GraphKnot[64];
		subGraph->knotMax = 64;
		subGraph->knotRadius = 3;
	}
	this->dragging = INVALID_KNOT_ID;
	this->selected = INVALID_KNOT_ID;
	this->currentSubGraphIndex = 0;
	this->channel = 0;
	ResetGraph();
}


void GraphEditButton::LoadCustomColors(COLORREF *customColors) // original name unknown
{
	int colorIndex;

#line 1307
	assert(customColors != NULL);
	for (colorIndex = 0; colorIndex < 16; colorIndex++)
	{
		CString key;
		key.Format("%d", colorIndex);
		customColors[colorIndex] = AfxGetApp()->GetProfileInt("Effects Ed Custom Colors", key, 0xffffff);
	}
}



void GraphEditButton::SetCustomColors(COLORREF *customColors, CColorDialog *colorDialog) // original name unknown
{
	assert(customColors != NULL);
	assert(colorDialog != NULL);
	colorDialog->m_cc.lpCustColors = customColors;
}

void GraphEditButton::SaveCustomColors(COLORREF *customColors) // original name unknown
{
	int colorIndex;

	assert(customColors != NULL);
	for (colorIndex = 0; colorIndex < 16; colorIndex++)
	{
		CString key;
		key.Format("%d", colorIndex);
		if (customColors[colorIndex] == 0xffffff)
			AfxGetApp()->WriteProfileString("Effects Ed Custom Colors", key, NULL);
		else
			AfxGetApp()->WriteProfileInt("Effects Ed Custom Colors", key, customColors[colorIndex]);
	}
}

void GraphEditButton::OnRButtonDown(UINT nFlags, CPoint point)
{
	CRect rect;

	GetClientRect(&rect);
	if (point.x <= rect.right && point.y <= rect.bottom && point.x >= 0 && point.y >= 0)
	{
		EndDrag();
		this->selected = FindKnotAtPoint(&point);
		InvalidateRect(NULL);
		CMenu menu;
		menu.CreatePopupMenu();
		if (this->graphType == GT_COLOR)
		{
			if (this->selected != INVALID_KNOT_ID)
			{
				menu.AppendMenu(MF_STRING, 5, "&Pick Color (ctrl-click)...");
				menu.AppendMenu(MF_SEPARATOR);
			}
			if (this->graphType == GT_COLOR)
			{
				menu.AppendMenu(MF_STRING, 1, "&Red");
				menu.AppendMenu(MF_STRING, 2, "&Green");
				menu.AppendMenu(MF_STRING, 3, "&Blue");
				menu.AppendMenu(MF_SEPARATOR);
				menu.CheckMenuItem(1, this->channel == 0 ? MF_CHECKED : MF_UNCHECKED);
				menu.CheckMenuItem(2, this->channel == 1 ? MF_CHECKED : MF_UNCHECKED);
				menu.CheckMenuItem(3, this->channel == 2 ? MF_CHECKED : MF_UNCHECKED);
			}
		}
		menu.AppendMenu(MF_STRING, 4, "&Clear");
		if (this->selected != INVALID_KNOT_ID)
			menu.AppendMenu(MF_STRING, 12, "&Set Knot To Zero");
		AppendGraphMenu(&menu);
		ClientToScreen(&point);
		menu.TrackPopupMenu(TPM_RIGHTBUTTON, point.x, point.y, this);
	}
}

void GraphEditButton::OnLButtonDown(UINT nFlags, CPoint point)
{
	int knotId;
	float x;
	float y;
	float time;

	EndDrag();
	SetFocus();
	knotId = FindKnotAtPoint(&point);
	if (knotId != INVALID_KNOT_ID)
	{
		if (this->graphType == GT_COLOR && (nFlags & MK_CONTROL))
		{
			this->selected = knotId;
			InvalidateRect(NULL);
			PickKnotColor(knotId);
			return;
		}
	}
	else
	{
		PointToGraph(&point, &x, &y);
		knotId = FindLeftKnot(x);
		time = ClampValue(x, 0.0f, 1.0f);
		y = ClampValue(y, 0.0f, 1.0f);
		if (InsertKnot(knotId, time, &y, 1))
		{
			if (this->graphType == GT_COLOR && (nFlags & MK_CONTROL))
			{
				this->selected = knotId + 1;
				InvalidateRect(NULL);
				PickKnotColor(knotId + 1);
				return;
			}
			knotId++;
		}
		else
		{
			MessageBeep(0xffffffff);
			return;
		}
	}
	BeginDrag(knotId);
}
