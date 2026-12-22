#pragma once

// graph types (assert "this->graphType == GT_COLOR"; 1 from the asserted compare)
enum
{
	GT_SCALAR = 0,
	GT_COLOR = 1,
	GT_VECTOR = 2,
};

#define INVALID_KNOT_ID -1

struct GraphKnot
{
	float time;
	float value[3];
	POINT screen[3];
	bool visible;
};

struct GraphSubGraph
{
	GraphKnot *knots;
	int knotCount;
	int knotMax;
	int knotRadius;
};

// curve editor button; layout from the constructor and destructor
class GraphEditButton : public CButton
{
	DECLARE_DYNCREATE(GraphEditButton)

public:
	GraphEditButton();
	virtual ~GraphEditButton();

	void CreateDrawObjects();
	int GetSubGraphCount();
	GraphSubGraph *GetCurrentSubGraph();
	void SetCurrentSubGraph(int subGraphIndex);
	int GetCurrentSubGraphIndex() { return currentSubGraphIndex; }
	void SetRelativeToAxis(bool value) { m_relativeToAxis = value; }
	int FindKnotAtPoint(POINT *pos);
	float ClampValue(float value, float min, float max);
	bool IsNear(float a, float b);
	bool IsNearOrBelow(float a, float b);
	bool ClampToGraph(float x, float y, float *outX, float *outY);
	void PointToGraph(POINT *point, float *outX, float *outY);
	int FindLeftKnot(float x);
	void AppendGraphMenu(CMenu *menu);
	void BeginDrag(int knotId);
	void SwapKnots(int knot0, int knot1);
	void NotifyParent();
	void DrawColorBar(CDC *dc);
	void DrawLine(CDC *dc, int x0, int y0, int x1, int y1);
	void DrawBorder(CDC *dc);
	void DrawGrid(CDC *dc);
	void DrawCurve(CDC *dc, BOOL enabled, GraphSubGraph *subGraph);
	void DrawKnots(CDC *dc, GraphSubGraph *subGraph);
	void DrawSelectedKnot(CDC *dc, GraphSubGraph *subGraph);
	bool IsEndKnot(int knotId);
	void ResetSubGraph();
	int GetKnots(float *knotTupleReplyBuffer, int dimensions, int maxKnotTupleCount, int firstKnotIndex);
	void GetKnot(float *domainReply, float *rangeReply, int knotIndex, int dimensions);
	int GetKnotCount();
	void UpdateKnotScreenPos(int knotId, GraphSubGraph *subGraph);
	void UpdateLayout(GraphSubGraph *subGraph);
	void RemoveKnot(int knotRemoveId);
	void RemoveHiddenKnots();
	bool InsertKnot(int leftKnotId, float domain, const float *range, int dimensions);
	void EndDrag();
	bool SetKnot(float domain, const float *rangeValues, int dimensions);
	void ResetGraph();
	void SetChannel(int channel);
	void InitGraph(int graphType, bool dual, bool centered);
	void PickKnotColor(int knotId);
	void LoadCustomColors(COLORREF *customColors);
	void SetCustomColors(COLORREF *customColors, CColorDialog *colorDialog);
	void SaveCustomColors(COLORREF *customColors);

	GraphSubGraph *subGraphs;
	int subGraphCount;
	bool dual;
	int graphType;
	bool centered;
	bool m_relativeToAxis;
	CPen m_pen64;
	CPen m_gridPen8;
	CPen m_gridPen4;
	CPen m_borderPen;
	CPen m_curvePen;
	CPen m_dimPen;
	CPen m_channelPen[3];
	CPen m_channelLightPen[3];
	CPen m_channelDimPen[3];
	CBrush m_nullBrush;
	CBrush m_backBrush;
	HCURSOR m_moveCursor;
	HCURSOR m_crossCursor;
	CRect m_rect;
	int width;
	int height;
	int dragging;
	int selected;
	int channel;
	int currentSubGraphIndex;

protected:
	afx_msg void OnPaint();
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnKillFocus(CWnd *pNewWnd);
	afx_msg void OnRed();
	afx_msg void OnGreen();
	afx_msg void OnBlue();
	afx_msg void OnClear();
	afx_msg void OnPickColor();
	afx_msg void OnGraph1();
	afx_msg void OnGraph2();
	afx_msg void OnGraph3();
	afx_msg void OnGraph4();
	afx_msg void OnGraph5();
	afx_msg void OnGraph6();
	afx_msg void OnSetKnotToZero();
	DECLARE_MESSAGE_MAP()
};
