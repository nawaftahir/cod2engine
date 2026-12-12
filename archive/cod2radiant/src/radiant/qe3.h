#pragma once

// Editor globals (Q3Radiant qe3.h).
#include <stddef.h>
#include <stdio.h>
#include "qertypes.h"
#include "mru.h"

class CMainFrame;
class CPrefsDlg;
class AbstractFileWrapper;
class CCamWnd;
class CClipPoint;
class CFile;
class CMemFile;
class CSurfaceDlg;
class CWnd;
struct GfxPointVertex;
union GfxColor;
class idPointListInterface;

#define MAX_POINTS 2048
#define MAX_EDGES 512
#define MAX_MOVE_POINTS 4096

struct pedge_t
{
	int p1, p2;
	face_t *f1, *f2;
};

struct texturewin_t
{
	int width, height;
	int originy;
	int m_nTotalHeight;
	texdef_t texdef;
};

struct SavedInfo_t
{
	int iSize;
	int iTexMenu; // nearest, linear, etc
	char szProject[256]; // last project loaded
	vec4_t colors[24];
	int exclude;
	int m_nTextureTweak;
	int exclude2;
};

struct qeglobals_t
{
	int d_showgrid;
	int d_gridsize;
	int d_num_entities;
	entity_t *d_project_entity;
	vec3_t d_new_brush_bottom;
	vec3_t d_new_brush_top;
	HINSTANCE d_hInstance;
	HWND d_hwndMain;
	HWND d_hwndCamera;
	HWND d_hwndEdit;
	HWND d_hwndEntity;
	HWND d_hwndTexture;
	HWND d_hwndXY;
	HWND d_hwndZ;
	HWND d_hwndStatus;
	HWND d_hwndGroup;
	int d_unused50;
	vec3_t d_points[MAX_POINTS];
	int d_numpoints;
	pedge_t d_edges[MAX_EDGES];
	int d_numedges;
	int d_num_move_points;
	float *d_move_points[MAX_MOVE_POINTS];
	// patch points: selected ones and the ones hidden under them
	vec3_t d_patchPoints[16384];
	int d_numPatchPoints;
	vec3_t d_patchPoints2[16384];
	int d_numPatchPoints2;
	int activeMaterial; // texture, lightmap
	int activeTexdef;
	texturewin_t d_texturewin;
	float d_texelScale;
	int patchCopied;
	int patchWidth;
	int patchHeight;
	float patchSt[16][16][2];
	int d_unused6c8ac[10];
	LPMRUMENU d_lpMruMenu;
	SavedInfo_t d_savedinfo;
	int d_workcount;
	// connect entities uses the last two brushes selected
	int d_select_count;
	brush_t *d_select_order[2];
	vec3_t d_select_translate; // for dragging w/o making new display lists
	int d_select_mode;
	idPointListInterface *selectObject;
	int d_surfFitMode;
	int d_surfFitWidth;
	int d_surfFitHeight;
	void *d_font_list;
	void *d_white;
	void *d_opaque;
	void *d_additive;
	int d_parsed_brushes;
	int d_unused6cbb0;
	int d_selectRectX[2];
	int d_selectRectY[2];
	void (*d_selectRectFunc)(int x1, int y1, int x2, int y2, float *planes);
	int use_ini;
	char use_ini_registry[64];
	int dontDrawSelectedOutlines;
	int dontDrawSelectedTint;
	bool d_dragSelected;
	bool d_dragDeselected;
	bool bLockPatchVerts;
	bool bUnlockPatchVerts;
	double d_frametime;
	double d_oldtime;
	orientation_t d_orient; // map to world of the prefab being drawn or edited
	int d_mayaExportTotal;
	int d_mayaExportCount;
};

#define QE_OFFSET(f, o) typedef char qe_##f[(offsetof(qeglobals_t, f) == o) ? 1 : -1]
QE_OFFSET(d_points, 0x54);
QE_OFFSET(d_num_move_points, 0x805c);
QE_OFFSET(d_patchPoints, 0xc060);
QE_OFFSET(activeMaterial, 0x6c068);
QE_OFFSET(patchSt, 0x6c0ac);
QE_OFFSET(d_lpMruMenu, 0x6c8d4);
QE_OFFSET(d_workcount, 0x6cb6c);
QE_OFFSET(d_select_mode, 0x6cb88);
QE_OFFSET(d_parsed_brushes, 0x6cbac);
QE_OFFSET(use_ini, 0x6cbc8);
QE_OFFSET(d_frametime, 0x6cc18);
QE_OFFSET(d_orient, 0x6cc28);
QE_OFFSET(d_mayaExportCount, 0x6cc5c);
#undef QE_OFFSET

extern qeglobals_t g_qeglobals;
extern entityInst_t *world_entity;
extern brush_t active_brushes;
extern brush_t selected_brushes;
extern int g_nUpdateBits;
extern CMainFrame *g_pParentWnd;
extern CPrefsDlg &g_PrefsDlg;

// script_linkName/script_linkTo ids of one entity
struct LinkList
{
	int id[32];
	int size;
	bool full;
};

#include "Winding.h"
#include "brush.h"
#include "mesh.h"
#include "Pmesh.h"
#include "entity.h"
#include "eclass.h"
#include "select.h"
#include "map.h"
#include "Undo.h"
#include "textures.h"
#include "z.h"
#include "mapparsing.h"

// AdvCurveDlg.cpp
float CurveEdit_GetInnerRadius();
float CurveEdit_GetOuterRadius();
float CurveEdit_GetAmplitude();

// CamWnd.cpp

// csg.cpp
void CSG_MakeHollow();
brush_t *Brush_MergeList(brush_t *brushList, bool onlyshape);
void CSG_Merge();
bool CSG_FaceVisible(winding_t *w, const plane_t *plane, brushdef_t *skip, brush_t *b, int faceIndex);
void Select_AutoCaulk();

// DialogInfo.cpp
void ShowInfoDialog(const char *pText);
void HideInfoDialog();

// dlgcamera.cpp
void showCameraInspector();

// drag.cpp
extern int pressx;
void Drag_Begin(int x, int y, int buttons, const float *xaxis, const float *yaxis, const float *origin, const float *dir, void (*pfnDragRect)(int, int, int, int, float *));
void Drag_MouseMoved(int x, int y, int buttons, float *origin, float *dir);
void Drag_MouseUp(int buttons);

// draw.cpp
int Draw_AddPoint(const float *pos, const void *color, int width, int vertCount, int maxVertCount, GfxPointVertex *verts);
int Draw_FlushPoints(int vertCount, int width, GfxPointVertex *verts);
int R_Add3DLine(GfxPointVertex *verts, const float *p1, const float *p2, const void *color, int width, int vertCount, int maxVertCount);
int Draw_AddLine2D(float p1x, float p1y, float p2x, float p2y, const void *color, int width, int vertCount, int maxVertCount, GfxPointVertex *verts);
int Draw_FlushLines(int vertCount, int width, GfxPointVertex *verts);
void Patch_FindSelectedArrayPoint();
void Draw_SelectedPoints();
void Draw_SelectionQuad(float (*xyzw)[4]);
const float *Draw_PixelCenter(float scale, int width, int height, int nDim1, int nDim2, int nDim3, const float *in, float *out);

// GfxWrapper.cpp
extern HMODULE gfxDll;
void Editor_LostVisuals();
extern "C" void R_BeginRegistrationInternal();
extern "C" void Renderer_Unload();

// MainFrm.cpp
extern bool g_bScreenUpdates;
extern float g_activeXYScale;
void HandlePopup(CWnd *pWnd, UINT nID);
void LoadCommandMap();
bool LoadWindowPlacement(const char *pszName, HWND hwnd);
void SaveWindowPlacement(HWND hwnd, const char *pszName);
void DoFlip(const char *name, int axis);
extern "C" void Sys_UpdateWindows(unsigned v);
extern "C" void CMainFrame_UpdatePatchToolbarButtons(CMainFrame *self);
void Map_CheckBrushList(brush_t *brushList, const char *msg);
void Map_CheckEntityList(entityInst_t *entList, const char *msg);
void Map_CheckConsistency(const char *msg);

// PatchDialog.cpp
void DoPatchInspector();
void UpdatePatchInspector();

// points.cpp
void Pointfile_Next();
void Pointfile_Prev();
void Pointfile_Check();
void Pointfile_Draw();
void Pointfile_Clear();
int Pointfile_HasPoints();

// qe3.cpp
extern char com_token[];
extern int g_numentities;
extern int g_numbrushes;
char *AllocMaterialString(const char *str);
void QE_CheckAutoSave();
void Init_ScanWeapons(const char *folder);
int QE_LoadProject(const char *projectfile);
int QE_SaveProject(const char *file);
void Map_ParseLinkList(LinkList *out, const char *linkTo);
bool Entity_RemoveScriptLink(entity_t *src, entity_t *dst);
extern "C" void SetViewToEntity();
void ConnectEntities();
void LinkSelectedEntities();
int QE_SingleBrush(bool bQuiet = false);
void QE_ConvertDOSToUnixName(char *dst, const char *src);
void QE_CountBrushesAndUpdateStatusBar();
char *COM_Parse(char *data);
int ParseCommandLine(char *cmdLine, char **argv, int maxArgs);

// Radiant.cpp
extern bool g_bBuildList;

// SurfaceDlg.cpp
void Surf_UpdateInspector();
extern "C" void Surf_OpenInspector();

// com_tools.cpp
void Engine_Init(const char *basepath, const char *game, const char *basegame);
extern "C" void Engine_Shutdown();

// VehicleDlg.cpp
void VehicleDlg_Close();
void VehicleDlg_SetScriptGroupKey(const char *group);
void VehicleDlg_SetPair(const char *key, const char *value);
void VehicleDlg_RemovePair(const char *key);
void VehicleDlg_ShowHelp(const char *text);

// vertsel.cpp
void SetupVertexSelection();
void SelectEdgeByRay(vec3_t org, vec3_t dir);
void SelectVertexByRay(vec3_t org, vec3_t dir);
void Patch_ClickControlPoint_C(const float *org, const float *dir, unsigned int buttons);

// win_dlg.cpp
void DoProjectSettings();
void DoFind();
void DoGotoPosition();
void DoSides(bool bCone, bool bSphere, bool bTorus);
void DoScriptGroup();
BOOL CALLBACK MayaExportDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
void DoMayaExport();
void DoAbout();

// win_ent.cpp
extern entity_t *edit_entity;
extern int inspector_mode;
void FillClassList();
BOOL CreateEntityWindow(HINSTANCE hInstance);
void SetInspectorMode(int iType);
void SetKeyValuePairs();
int UpdateSelection(int iItem, eclass_t *pec);
void AddProp();
void MOVE(HWND e, int x, int y, int w, int h, HWND hwndPlacement, int swp);
void LayoutForMode(int iWidth, int iHeight);
LRESULT CALLBACK EntityWndProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);

// win_main.cpp
BOOL DoColor(int iIndex);
BOOL DoMru(HWND hWnd, WORD wId);
void MFCCreate(HINSTANCE hInstance);
BOOL SaveRegistryInfo(const char *pszName, void *pvBuf, long lSize);
BOOL LoadRegistryInfo(const char *pszName, void *pvBuf, long *plSize);
void SaveWindowState(HWND hWnd, const char *pszName);
BOOL LoadWindowState(const char *pszName, HWND hWnd);
void Sys_UpdateStatusBar();
void Sys_Status(const char *psz, int part);

// win_qe3.cpp
extern HCURSOR waitcursor;
void Sys_MarkMapModified();
void Sys_SetTitle(char *text);
void Sys_BeginWait();
void Sys_EndWait();
void Sys_GetCursorPos(int *x, int *y);
void Sys_SetCursorPos(int x, int y);
char *TranslateString(const char *string);
void Sys_Printf(const char *text, ...);
double Sys_DoubleTime();
void QE_Error(const char *error, ...);
void Warning(const char *error, ...);
bool ConfirmModified();
bool ConfirmAllModified();
void OpenDialog();
void ProjectDialog();
void SaveAsDialog(bool bRegion);

// XYWnd.cpp
extern bool g_bClipMode;
extern CClipPoint g_Clip1;
extern CClipPoint g_Clip2;
extern bool g_bSwitch;
extern brush_t g_brBackSplits;
extern brush_t g_brFrontSplits;
extern bool g_bRotateMode;
extern bool g_bScaleMode;
extern int g_nScaleHow;
extern float g_vRotation[3];
extern bool g_bCrossHairs;
extern float g_vRotateOrigin[3];
extern CClipPoint g_Clip3;
extern const char *g_pDimStrings[3];
extern const char *g_pOrgStrings[3];
extern bool g_bRogueClipMode;
int GridSizeToRotateStep();
void WXY_Print();
void ProduceSplitLists();
void XY_DragSelectPlanes(int left, int top, int right, int bottom, float *out);
bool FilterBrush(brush_t *b);
bool BrushDef_IsFiltered(brushdef_t *b);
void ConnectEntitiesByTargetname();
void ConnectEntitiesByScriptLinkName();
void Cam_BrushColor2d(brush_t *b, unsigned int *outColor);

// csg.cpp is built without MFC
#ifdef __AFXWIN_H__
// map.cpp
void UniqueTargetName(CString &name);
void Map_GetNextExportId(CString &name);

// MainFrm.cpp
extern CStringArray g_ModelOptions;
extern CStringArray g_ModelSelected;
extern CString g_strAppPath;
extern CString g_strFilter;
extern CString g_strProject;

// win_ent.cpp
BOOL GetSelectAllCriteria(CString &strKey, CString &strVal);

// win_main.cpp
void FindReplace(CString &strContents, const char *pTag, const char *pValue);

// win_qe3.cpp
void AddSlash(CString &strPath);
bool ExtractPath_and_Filename(const char *path, CString &dir, CString &file);

// XYWnd.cpp
extern CString g_strStatus;
extern CString g_strDim;
extern CMemFile g_Clipboard;
#endif
