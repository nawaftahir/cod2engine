#pragma once

BOOL CreateChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, DWORD dwStyle, DWORD dwExStyle);
void PlaceChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, int nID);
void DockControlBarNextTo(CControlBar *pBar, CControlBar *pLeftOf, UINT nDockBarID);
