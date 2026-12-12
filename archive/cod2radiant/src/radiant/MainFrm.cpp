#include "stdafx.h"
#include "Undo.h"
#include "SurfaceDlg.h"
#include "z.h"
#include "FindTextureDlg.h"
#include "radiant_wnd.h"
#include "PrefsDlg.h"
#include "FilterSettings.h"
#include "entityw.h"
#include "RotateDlg.h"
#include "MapInfo.h"
#include "EntityListDlg.h"
#include "CommandsDlg.h"
#include "NewProjDlg.h"
#include "ScaleDialog.h"
#include "PatchDensityDlg.h"
#include "TerrainDensityDlg.h"
#include "DialogThick.h"
#include "AdvCurveDlg.h"
#include "VertEditDlg.h"
#include "VehicleDlg.h"
#include "ModelDlg.h"
#include "../src/universal/com_math.h"
#include "../src/script/script_public.h"
#include "../src/universal/dvar.h"
#include "../src/universal/q_shared.h"
#define Q_stricmp I_stricmp
// splines has its own vec4_t class and DotProduct macro
#define vec4_t idVec4_t
#define DotProduct(a, b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#include "../src/universal/splines/splines.h"
#undef vec4_t
#undef DotProduct
#include "../src/universal/assertive.h"
#include <math.h>
#include <time.h>
#include <stdio.h>

// Functions are in retail address order.

bool P4_OpenForEdit(int *);
bool P4_Submit(int *);
bool P4_AddFile(int *);
bool P4_Sync(int *);

extern "C" {
}

// Q3 g_bScreenUpdates
bool g_bScreenUpdates = true;


// Values from retail .data 0x58fbf0
SCommandInfo g_Commands[] =
{
  {"ToggleOutlineDraw", 'J', 0x00, 0x814f},
  {"ToggleTintDraw", 'J', 0x01, 0x8194},
  {"CSGMerge", 'U', 0x04, 0x809f},
  {"AutoCaulk", 'C', 0x02, 0x81c4},
  {"ViewFilters", 'F', 0x00, 0x8150},
  {"HideSelected", 'H', 0x00, 0x809b},
  {"HideUnSelected", 'H', 0x02, 0x80a6},
  {"ShowHidden", 'H', 0x01, 0x809c},
  {"BendMode", 'B', 0x00, 0x8072},
  {"FitFace", 'B', 0x04, 0x814b},
  {"FitBrush", 'B', 0x01, 0x814a},
  {"AdvancedCurveEdit", 'Y', 0x00, 0x816a},
  {"SelectionKeyValue", 'F', 0x05, 0x816d},
  {"ToggleLockPatchVertices", 190, 0x04, 0x8174},
  {"ToggleUnlockPatchVertices", 190, 0x05, 0x8173},
  {"ToggleTurnTerrainEdges", 191, 0x04, 0x8175},
  {"ShowTexturesInUse", 'U', 0x00, 0x80ce},
  {"ViewTextures", 'T', 0x00, 0x80fa},
  {"ThickenPatch", 'T', 0x05, 0x8088},
  {"AddTerrainRow", 'A', 0x05, 0x8181},
  {"ExtrudeTerrainRow", 'O', 0x02, 0x81a8},
  {"RemoveTerrainRow", 'Q', 0x05, 0x8182},
  {"SplitPatch", 'X', 0x05, 0x8186},
  {"SurfaceInspector", 'S', 0x00, 0x8111},
  {"PatchInspector", 'S', 0x01, 0x8144},
  {"CyclePatchCap", 'P', 0x05, 0x8089},
  {"TolerantWeld", 'J', 0x01, 0x8183},
  {"RedisperseVertices", 'F', 0x01, 0x8192},
  {"RedisperseRows", 'E', 0x01, 0x8078},
  {"RedisperseCols", 'E', 0x05, 0x8079},
  {"InvertCurveTextureX", 'I', 0x05, 0x8087},
  {"InvertCurveTextureY", 'I', 0x01, 0x8083},
  {"InvertCurve", 'I', 0x04, 0x8071},
  {"IncPatchColumn", VK_ADD, 0x05, 0x8064},
  {"IncPatchRow", VK_ADD, 0x04, 0x8063},
  {"DecPatchColumn", VK_SUBTRACT, 0x05, 0x8066},
  {"DecPatchRow", VK_SUBTRACT, 0x04, 0x8065},
  {"Patch TAB", VK_TAB, 0x00, 0x8141},
  {"Patch TAB", VK_TAB, 0x01, 0x8141},
  {"TogglePatchWireframes", 'W', 0x01, 0x8059},
  {"SelectNudgeDown", VK_DOWN, 0x02, 0x8052},
  {"EntityColor", 'K', 0x00, 0x810c},
  {"CameraForward", VK_UP, 0x00, 0x8123},
  {"CameraBack", VK_DOWN, 0x00, 0x8124},
  {"CameraLeft", VK_LEFT, 0x00, 0x8121},
  {"CameraRight", VK_RIGHT, 0x00, 0x8122},
  {"Vertex Select Up", VK_UP, 0x04, 0x818d},
  {"Vertex Select Down", VK_DOWN, 0x04, 0x818e},
  {"CameraUp", 'D', 0x00, 0x811f},
  {"CameraDown", 'C', 0x00, 0x8120},
  {"CameraAngleUp", 'A', 0x00, 0x8125},
  {"CameraAngleDown", 'Z', 0x00, 0x8126},
  {"CameraStrafeRight", 190, 0x00, 0x8128},
  {"CameraStrafeLeft", 188, 0x00, 0x8127},
  {"ToggleGrid", '0', 0x00, 0x8129},
  {"SetGrid1", '1', 0x00, 0x8116},
  {"SetGrid2", '2', 0x00, 0x8117},
  {"SetGrid4", '3', 0x00, 0x8118},
  {"SetGrid8", '4', 0x00, 0x8119},
  {"SetGrid16", '5', 0x00, 0x811a},
  {"SetGrid32", '6', 0x00, 0x811b},
  {"SetGrid64", '7', 0x00, 0x811c},
  {"SetGrid256", '8', 0x00, 0x811d},
  {"SetGrid512", '9', 0x00, 0x811e},
  {"DragEdges", 'E', 0x00, 0x80ee},
  {"DragVertices", 'V', 0x00, 0x80ed},
  {"ViewEntityInfo", 'N', 0x00, 0x80f9},
  {"ViewConsole", 'O', 0x00, 0x80f8},
  {"CloneSelection", VK_SPACE, 0x00, 0x80e9},
  {"DeleteSelection", VK_BACK, 0x00, 0x80eb},
  {"UnSelectSelection", VK_ESCAPE, 0x00, 0x80ea},
  {"InvertSelection", 'I', 0x00, 0x814d},
  {"CenterView", VK_END, 0x00, 0x80b9},
  {"ZoomOut", VK_INSERT, 0x00, 0x80e4},
  {"ZoomIn", VK_DELETE, 0x00, 0x80e3},
  {"SelectPrev", 188, 0x01, 0x8189},
  {"SelectNext", 190, 0x01, 0x8188},
  {"UpFloor", VK_PRIOR, 0x00, 0x80ba},
  {"DownFloor", VK_NEXT, 0x00, 0x80bb},
  {"LinkSelectionToggle", 'O', 0x01, 0x43d},
  {"ToggleClipper", 'X', 0x00, 0x800f},
  {"ToggleCrosshairs", 'X', 0x01, 0x814c},
  {"ToggleTexMoveLock", 'T', 0x01, 0x8011},
  {"ToggleTexRotateLock", 'R', 0x01, 0x8043},
  {"ToggleLightmapLock", 0, 0x00, 0x81d5},
  {"ToggleRealtime", 'R', 0x04, 0x800e},
  {"EntityList", 'L', 0x00, 0x8013},
  {"Preferences", 'P', 0x00, 0x8010},
  {"ToggleCamera", 'C', 0x05, 0x812d},
  {"ToggleConsole", 'O', 0x00, 0x812c},
  {"ToggleView", 'V', 0x05, 0x812f},
  {"DropVertices", 'D', 0x07, 0x81bd},
  {"ToggleZ", 'Z', 0x05, 0x812e},
  {"ConnectSelection", 'W', 0x00, 0x80fd},
  {"SetViewToEntity", VK_F6, 0x00, 0x81ba},
  {"SplaySelection", 'W', 0x02, 0x8185},
  {"SelectConnectedEntities", 'E', 0x06, 0x816e},
  {"PatchMatrixTranspose", 'M', 0x05, 0x808a},
  {"MakeDetail", 'D', 0x05, 0x8112},
  {"MakeWeaponClip", 'W', 0x05, 0xc4},
  {"MakeNonColliding", 189, 0x05, 0xc5},
  {"MakeSplitCoplanarGeo", 0, 0x00, 0x81c7},
  {"MakeDontSplitCoplanarGeo", 0, 0x00, 0x81c8},
  {"MapInfo", 'M', 0x00, 0x8012},
  {"NextLeakSpot", 'K', 0x05, 0x8100},
  {"PrevLeakSpot", 'L', 0x05, 0x8101},
  {"FileOpen", 'O', 0x04, 0xe101},
  {"FileSave", 'S', 0x04, 0xe103},
  {"Quit", 0, 0x00, 0x80b7},
  {"NextView", VK_TAB, 0x04, 0x8015},
  {"ClipSelected", VK_RETURN, 0x00, 0x801b},
  {"SplitSelected", VK_RETURN, 0x01, 0x801a},
  {"FlipClip", VK_RETURN, 0x04, 0x801c},
  {"MouseRotate", 'R', 0x00, 0x802a},
  {"Copy", 'C', 0x04, 0x810f},
  {"Paste", 'V', 0x04, 0x8110},
  {"Undo", 'Z', 0x04, 0xe12b},
  {"Redo", 'Y', 0x04, 0xe12c},
  {"ZZoomOut", VK_INSERT, 0x04, 0x80e8},
  {"ZZoomIn", VK_DELETE, 0x04, 0x80e7},
  {"TexDecrement", VK_SUBTRACT, 0x01, 0x8130},
  {"TexIncrement", VK_ADD, 0x01, 0x8131},
  {"TextureFit", 'F', 0x04, 0x8132},
  {"TextureFitAll", 'F', 0x06, 0x81d2},
  {"TexRotateClock", VK_LEFT, 0x04, 0x8133},
  {"TexRotateCounter", VK_RIGHT, 0x04, 0x8134},
  {"TexShiftLeft", VK_LEFT, 0x01, 0x8137},
  {"TexShiftRight", VK_RIGHT, 0x01, 0x8138},
  {"TexShiftUp", VK_UP, 0x01, 0x8139},
  {"TexShiftDown", VK_DOWN, 0x01, 0x813a},
  {"TexLayerCycle", 'L', 0x01, 0x81d6},
  {"TexLayerMaterial", 0, 0x00, 0x81d0},
  {"TexLayerLightmap", 0, 0x00, 0x81d1},
  {"GridDown", 219, 0x00, 0x813c},
  {"GridUp", 221, 0x00, 0x813b},
  {"TexScaleLeft", VK_LEFT, 0x04, 0x813d},
  {"TexScaleRight", VK_RIGHT, 0x04, 0x813e},
  {"LightShiftUp", 221, 0x02, 0x8179},
  {"LightShiftDown", 219, 0x02, 0x817a},
  {"CyclinderHeightUp", 190, 0x02, 0x8198},
  {"CyclinderHeightDown", 188, 0x02, 0x8199},
  {"AssociateEntities", 'G', 0x01, 0x817e},
  {"VehicleGroup", 'V', 0x01, 0x81c5},
  {"DisassociateEntities", 'G', 0x05, 0x817f},
  {"SelectedAssociated", 'X', 0x04, 0x8180},
  {"OverBrightShiftUp", 221, 0x01, 0x817b},
  {"OverBrightShiftDown", 219, 0x01, 0x817c},
  {"CubicClipZoomOut", 221, 0x04, 0x8033},
  {"CubicClipZoomIn", 219, 0x04, 0x8034},
  {"ToggleCubicClip", 220, 0x04, 0x8031},
  {"MoveSelectionDOWN", VK_SUBTRACT, 0x00, 0x803d},
  {"MoveSelectionUP", VK_ADD, 0x00, 0x803f},
  {"LinkSelected", 'K', 0x02, 0x81bb},
  {"SelectNudgeLeft", VK_LEFT, 0x02, 0x804f},
  {"GetDistance", VK_F1, 0x02, 0x819a},
  {"AutoEdgeTurn", VK_F2, 0x02, 0x819b},
  {"SelectNudgeRight", VK_RIGHT, 0x02, 0x8050},
  {"SelectNudgeUp", VK_UP, 0x02, 0x8051},
  {"CycleCapTexturePatch", 'N', 0x05, 0x8089},
  {"NaturalizePatch", 'N', 0x04, 0x807a},
  {"ToggleSnapToGrid", 'G', 0x06, 0x8019},
  {"SelectSnapPointsToGrid", 'G', 0x04, 0x8143},
  {"ShowAllTextures", 'A', 0x04, 0x80cd},
  {"SelectAllOfType", 'A', 0x01, 0x8145},
  {"SelectAllOfTypeRecurse", 'A', 0x02, 0x81bc},
  {"CapCurrentCurve", 'C', 0x01, 0x8075},
  {"MakeStructural", 'S', 0x05, 0x8113},
  {"Center2DOnCamera", 'X', 0x02, 0x8154},
  {"EnterPrefab", VK_NEXT, 0x02, 0x8195},
  {"LeavePrefab", VK_PRIOR, 0x02, 0x8196},
  {"ToggleFilterWorld", '1', 0x02, 0x8155},
  {"ToggleFilterEntities", '2', 0x02, 0x8156},
  {"ToggleFilterTerrain", '3', 0x02, 0x8164},
  {"ToggleFilterTranslucent", '4', 0x02, 0x8158},
  {"ToggleFilterWater", '5', 0x02, 0x8159},
  {"ToggleFilterCaulk", '6', 0x02, 0x815a},
  {"ToggleFilterClip", '7', 0x02, 0x815b},
  {"ToggleFilterConnections", '8', 0x02, 0x815c},
  {"ToggleFilterPathNodes", '9', 0x02, 0x815d},
  {"ToggleFilterActionNodes", '9', 0x06, 0xc2},
  {"ToggleFilterLights", '0', 0x02, 0x815e},
  {"ToggleFilterDetail", 'D', 0x04, 0x815f},
  {"ToggleFilterWeaponClip", 'W', 0x04, 0xc7},
  {"ToggleFilterNonColliding", 189, 0x04, 0xcf},
  {"ToggleFilterHintSkip", 'H', 0x04, 0x8160},
  {"ToggleFilterModels", 'M', 0x04, 0x8161},
  {"ToggleFilterPortals", 'P', 0x04, 0xc1},
  {"ToggleFilterTriggers", 'T', 0x04, 0x8163},
  {"ToggleFilterCurves", 'R', 0x02, 0x8157},
  {"ToggleFilterSky", 'A', 0x06, 0x8165},
  {"ToggleFilterMantle", 'M', 0x06, 0x81b0},
  {"ToggleFilterMantle", 'C', 0x06, 0x81b5},
  {"ToggleFilterStaticModels", 'B', 0x06, 0x8166},
  {"ToggleFilterStructural", 'S', 0x06, 0x8167},
  {"ToggleFilterNames", 'N', 0x06, 0x8169},
  {"ToggleFilterDecals", 'D', 0x02, 0xcd},
  {"ToggleFilterDecals", 'D', 0x06, 0xe3},
  {"VertEdit", 'G', 0x00, 0x81af},
  {"RefreshTextures", VK_F5, 0x00, 0x81b4}
};

int g_nCommandCount = sizeof(g_Commands) / sizeof(SCommandInfo);

// partial views for the shutdown path; instance and entity lists link through prev/next

// g_qeglobals at 0x10bcd14: mru menu = 0x11295fc, saved info = 0x1129600

CWnd *g_pEdit = NULL;
CMainFrame *g_pParentWnd = NULL;
int g_nUpdateBits = 0;
CString g_strAppPath;
CPrefsDlg g_Preferences;
CPrefsDlg &g_PrefsDlg = g_Preferences;
CAdvCurveEditDlg g_curveDialog(NULL);
CVertEditDlg g_VertEditDlg;
CVehicleDlg g_VehicleDlg;
CModelDlg g_ModelDlg;
CString g_strProject;
CString g_strFilter("");
CFilterSettings g_FilterSettings(NULL);
CFilterSettings &g_rFilterSettings = g_FilterSettings;
CStringArray g_ModelOptions;
CStringArray g_ModelSelected;

typedef char MainFrameSplitSize[(sizeof(CSplitterWnd) == 0xd8) ? 1 : -1];

#include "MainFrm.h"

typedef char MainFrameBaseSize[(sizeof(CFrameWnd) == 0xd0) ? 1 : -1];
typedef char MainFrameStatusOffset[(offsetof(CMainFrame, m_wndStatusBar) == 0xd0) ? 1 : -1];
typedef char MainFrameToolOffset[(offsetof(CMainFrame, m_wndToolBar) == 0x164) ? 1 : -1];
typedef char MainFrameDialogOffset[(offsetof(CMainFrame, m_wndDialogBar) == 0x218) ? 1 : -1];
typedef char MainFrameTextureOffset[(offsetof(CMainFrame, m_wndTextureBar) == 0x2b8) ? 1 : -1];
typedef char MainFrameStringsOffset[(offsetof(CMainFrame, m_strStatus) == 0x7a4) ? 1 : -1];
typedef char MainFrameSplit1Offset[(offsetof(CMainFrame, m_wndSplit1) == 0x500) ? 1 : -1];
typedef char MainFrameSplit3Offset[(offsetof(CMainFrame, m_wndSplit3) == 0x6b0) ? 1 : -1];
typedef char MainFrameXYOffset[(offsetof(CMainFrame, m_pXYWnd) == 0x788) ? 1 : -1];



// 0x00411000



SKeyInfo g_Keys[] =
{
  {"Space", VK_SPACE},
  {"Backspace", VK_BACK},
  {"Escape", VK_ESCAPE},
  {"End", VK_END},
  {"Insert", VK_INSERT},
  {"Delete", VK_DELETE},
  {"PageUp", VK_PRIOR},
  {"PageDown", VK_NEXT},
  {"Up", VK_UP},
  {"Down", VK_DOWN},
  {"Left", VK_LEFT},
  {"Right", VK_RIGHT},
  {"F1", VK_F1},
  {"F2", VK_F2},
  {"F3", VK_F3},
  {"F4", VK_F4},
  {"F5", VK_F5},
  {"F6", VK_F6},
  {"F7", VK_F7},
  {"F8", VK_F8},
  {"F9", VK_F9},
  {"F10", VK_F10},
  {"F11", VK_F11},
  {"F12", VK_F12},
  {"Tab", VK_TAB},
  {"Return", VK_RETURN},
  {"Comma", 188},
  {"Period", 190},
  {"Plus", VK_ADD},
  {"Multiply", VK_MULTIPLY},
  {"Subtract", VK_SUBTRACT},
  {"NumPad0", VK_NUMPAD0},
  {"NumPad1", VK_NUMPAD1},
  {"NumPad2", VK_NUMPAD2},
  {"NumPad3", VK_NUMPAD3},
  {"NumPad4", VK_NUMPAD4},
  {"NumPad5", VK_NUMPAD5},
  {"NumPad6", VK_NUMPAD6},
  {"NumPad7", VK_NUMPAD7},
  {"NumPad8", VK_NUMPAD8},
  {"NumPad9", VK_NUMPAD9},
  {"Minus", 189},
  {"[", 219},
  {"]", 221},
  {"\\", 220},
  {"~", 192}
};

int g_nKeyCount = sizeof(g_Keys) / sizeof(SKeyInfo);





// 0x00411001
#line 290
void Undo_Redo();
static UINT indicators[] = { ID_SEPARATOR, ID_SEPARATOR, ID_SEPARATOR, ID_SEPARATOR, ID_SEPARATOR, ID_SEPARATOR };
// 0x00411002
float g_activeXYScale = 0.0f;



// 0x00411003



// 0x00411004

// 0x00411210
IMPLEMENT_DYNAMIC(CMainFrame, CFrameWnd)
BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
  ON_WM_PARENTNOTIFY()
  ON_WM_CREATE()
  ON_WM_TIMER()
  ON_WM_DESTROY()
  ON_WM_CLOSE()
  ON_WM_KEYDOWN()
  ON_WM_SIZE()
  ON_COMMAND(0x8008, ToggleCamera)
  ON_COMMAND(0xe102, OnFileClose)
  ON_COMMAND(0x80b7, OnFileExit)
  ON_COMMAND(0x80fe, OnFileLoadproject)
  ON_COMMAND(0xe100, OnFileNew)
  ON_COMMAND(0xe101, OnFileOpen)
  ON_COMMAND(0x80c7, OnPointfileOpen)
  ON_COMMAND(0xe107, OnFilePrint)
  ON_COMMAND(0xe109, OnFilePrintPreview)
  ON_COMMAND(0xe103, OnFileSave)
  ON_COMMAND(0x80b8, OnFileSaveAs)
  ON_COMMAND(0x81bf, OnPerforceOpenForEdit)
  ON_COMMAND(0x81c0, OnPerforceSubmit)
  ON_COMMAND(0x81c1, OnPerforceAdd)
  ON_COMMAND(0x81c2, OnPerforceSync)
  ON_COMMAND(0x80c8, OnViewXy100)
  ON_COMMAND(0x80b9, OnViewCenter)
  ON_COMMAND(0x8188, OnSelectNext)
  ON_COMMAND(0x8189, OnSelectPrev)
  ON_COMMAND(0x80f8, OnViewConsole)
  ON_COMMAND(0x80bb, OnViewDownfloor)
  ON_COMMAND(0x43d, OnLinkKeepSelection)
  ON_COMMAND(0x80f9, OnViewEntity)
  ON_COMMAND(0x8006, OnViewYz)
  ON_COMMAND(0x80fa, OnViewTextureMode)
  ON_COMMAND(0x80ba, OnViewUpfloor)
  ON_COMMAND(0x8004, OnViewXy)
  ON_COMMAND(0x80e6, OnViewZ100)
  ON_COMMAND(0x80e3, OnViewZoomin)
  ON_COMMAND(0x80e4, OnViewZoomout)
  ON_COMMAND(0x80e7, OnViewZzoomin)
  ON_COMMAND(0x80e8, OnViewZzoomout)
  ON_COMMAND(0x8005, OnViewXz)
  ON_COMMAND(0x80ce, OnTexturesShowinuse)
  ON_COMMAND(0x8111, OnTexturesInspector)
  ON_COMMAND(0x80d2, OnMiscBenchmark)
  ON_COMMAND(0x80ff, OnMiscFindbrush)
  ON_COMMAND(0x8153, OnMiscGoToPosition)
  ON_COMMAND(0x8100, OnMiscNextleakspot)
  ON_COMMAND(0x8101, OnMiscPreviousleakspot)
  ON_COMMAND(0x810d, OnMiscPrintxy)
  ON_COMMAND(0x810c, OnMiscSelectentitycolor)
  ON_COMMAND(0xc8, OnScriptGroup)
  ON_COMMAND(0x81c5, OnMiscVehicleGroup)
  ON_COMMAND(0x81d8, OnReplaceModels)
  ON_COMMAND(0xce, OnDeleteExportables)
  ON_COMMAND(0x80f5, OnTextureBackground)
  ON_COMMAND(0xd1, OnColorsCameraBack)
  ON_COMMAND(0x80fb, OnColorsMajor)
  ON_COMMAND(0x80fc, OnColorsMinor)
  ON_COMMAND(0x80f6, OnColorsXyBackground)
  ON_COMMAND(0x810a, OnBrushArbitrarysided)
  ON_COMMAND(0x80bc, OnBrushFlipx)
  ON_COMMAND(0x80bd, OnBrushFlipy)
  ON_COMMAND(0x80be, OnBrushFlipz)
  ON_COMMAND(0x80bf, OnBrushRotatex)
  ON_COMMAND(0x80c0, OnBrushRotatey)
  ON_COMMAND(0x80c1, OnBrushRotatez)
  ON_COMMAND(0x80d3, OnRegionOff)
  ON_COMMAND(0x80d5, OnRegionSetbrush)
  ON_COMMAND(0x8114, OnRegionSetselection)
  ON_COMMAND(0x80ef, OnRegionSettallbrush)
  ON_COMMAND(0x80d4, OnRegionSetxy)
  ON_COMMAND(0x8109, OnSelectionArbitraryrotation)
  ON_COMMAND(0x80e9, OnSelectionClone)
  ON_COMMAND(0x80fd, OnSelectionConnect)
  ON_COMMAND(0x81bb, OnLinkSelected)
  ON_COMMAND(0x81ba, OnSetViewToEntity)
  ON_COMMAND(0x8185, OnSplay)
  ON_COMMAND(0x816e, OnSelectConnected)
  ON_COMMAND(0x809f, OnSelectionCsgmerge)
  ON_COMMAND(0x81c4, OnSelectionAutoCaulk)
  ON_COMMAND(0x814f, OnSelectionNoOutline)
  ON_COMMAND(0x8194, OnSelectionNoTint)
  ON_COMMAND(0x80eb, OnSelectionDelete)
  ON_COMMAND(0x80ea, OnSelectionDeselect)
  ON_COMMAND(0x80ee, OnSelectionDragEdges)
  ON_COMMAND(0x80ed, OnSelectionDragVertices)
  ON_COMMAND(0x8112, OnSelectionMakeDetail)
  ON_COMMAND(0x8113, OnSelectionMakeStructural)
  ON_COMMAND(0xc4, OnSelectionMakeWeaponclip)
  ON_COMMAND(0xc5, OnSelectionMakeNonColliding)
  ON_COMMAND(0x81c7, OnSelectionMakeSplitCoplanar)
  ON_COMMAND(0x81c8, OnSelectionMakeDontSplitCoplanar)
  ON_COMMAND(0x80d6, OnSelectionMakehollow)
  ON_COMMAND(0x80d8, OnSelectionCompleteTall)
  ON_COMMAND(0x80f0, OnSelectionInside)
  ON_COMMAND(0x80d7, OnSelectionPartialTall)
  ON_COMMAND(0x80da, OnSelectionTouching)
  ON_COMMAND(0x810b, OnSelectionUngroupentity)
  ON_COMMAND(0x816c, OnSelectionTargetname)
  ON_COMMAND(0xca, OnSelectionClassname)
  ON_COMMAND(0x816d, OnSelectionKeyValue)
  ON_COMMAND(0x81a2, OnMiscMayaExport)
  ON_COMMAND(0x800b, OnPopupRenderMethod)
  ON_COMMAND(0x8152, OnSplines)
  ON_COMMAND(0x800c, OnPopupSelection)
  ON_COMMAND(0x800d, OnViewChange)
  ON_COMMAND(0x800e, OnViewCameraupdate)
  ON_UPDATE_COMMAND_UI(0x800e, OnUpdateViewCameraupdate)
  ON_WM_SIZING()
  ON_COMMAND(0x810e, OnHelpAbout)
  ON_COMMAND(0x800f, OnViewClipper)
  ON_COMMAND(0x8126, OnCameraAngleDown)
  ON_COMMAND(0x8125, OnCameraAngleUp)
  ON_COMMAND(0x8124, OnCameraBack)
  ON_COMMAND(0x8120, OnCameraDown)
  ON_COMMAND(0x8123, OnCameraForward)
  ON_COMMAND(0x8121, OnCameraLeft)
  ON_COMMAND(0x8122, OnCameraRight)
  ON_COMMAND(0x8127, OnCameraStrafeleft)
  ON_COMMAND(0x8128, OnCameraStraferight)
  ON_COMMAND(0x811f, OnCameraUp)
  ON_COMMAND(0x818d, OnVertexSelectUp)
  ON_COMMAND(0x818e, OnVertexSelectDown)
  ON_COMMAND(0x818f, OnVertexSelectRight)
  ON_COMMAND(0x8190, OnVertexSelectLeft)
  ON_COMMAND(0x8129, OnGridToggle)
  ON_COMMAND(0x8010, OnPrefs)
  ON_COMMAND(0x812d, OnTogglecamera)
  ON_COMMAND(0x812c, OnToggleconsole)
  ON_COMMAND(0x812f, OnToggleview)
  ON_COMMAND(0x812e, OnTogglez)
  ON_COMMAND(0x8011, OnToggleLockMoves)
  ON_COMMAND(0x81d5, OnToggleLockLightmap)
  ON_COMMAND(0x8012, OnEditMapinfo)
  ON_COMMAND(0x8013, OnEditEntityinfo)
  ON_COMMAND(0x8015, OnViewNextview)
  ON_COMMAND(0x8016, OnHelpCommandlist)
  ON_COMMAND(0x8017, OnFileNewproject)
  ON_COMMAND(0x801c, OnFlipClip)
  ON_COMMAND(0x801b, OnClipSelected)
  ON_COMMAND(0x801a, OnSplitSelected)
  ON_COMMAND(0x801e, OnToggleviewXz)
  ON_COMMAND(0x801d, OnToggleviewYz)
  ON_COMMAND(0x8020, OnColorsBrush)
  ON_COMMAND(0x8022, OnColorsClipper)
  ON_COMMAND(0x81aa, OnColorsWireframe)
  ON_COMMAND(0x801f, OnColorsGridText)
  ON_COMMAND(0x8021, OnColorsSelectedbrush)
  ON_COMMAND(0x8193, OnColorsSelectedbrushCamera)
  ON_COMMAND(0x8023, OnColorsGridblock)
  ON_COMMAND(0x8024, OnColorsViewname)
  ON_COMMAND(0x816b, OnColorsDetailBrush)
  ON_COMMAND(0x817d, OnColorsToggleDrawSurfs)
  ON_COMMAND(0xc3, OnColorsWeaponclip)
  ON_COMMAND(0xd0, OnColors22)
  ON_COMMAND(0x8171, OnColorsSelfaceCamera)
  ON_COMMAND(0xbd, OnColorsFuncGroup)
  ON_COMMAND(0xd3, OnColorsFuncCullGroup)
  ON_COMMAND(0xd4, OnColorsSizeInfo)
  ON_COMMAND(0xd5, OnColorsModel)
  ON_COMMAND(0x8025, OnThemeQ4)
  ON_COMMAND(0x8026, OnThemeQ3)
  ON_COMMAND(0x8027, OnThemeBlackGreen)
  ON_COMMAND(0x8177, OnThemeInverted)
  ON_COMMAND(0xd2, OnThemePreston)
  ON_COMMAND(0x8019, OnSnaptogrid)
  ON_COMMAND(0x8029, OnSelectScale)
  ON_COMMAND(0x802a, OnSelectMouserotate)
  ON_COMMAND(0x810f, OnEditCopybrush)
  ON_COMMAND(0x8110, OnEditPastebrush)
  ON_COMMAND(0xe12b, OnEditUndo)
  ON_COMMAND(0xe12c, OnEditRedo)
  ON_UPDATE_COMMAND_UI(0xe12b, OnUpdateEditUndo)
  ON_UPDATE_COMMAND_UI(0xe12c, OnUpdateEditRedo)
  ON_COMMAND(0x814d, OnSelectionInvert)
  ON_COMMAND(0x8130, OnSelectionTextureSnapDec)
  ON_COMMAND(0x8132, OnTextureFit)
  ON_COMMAND(0x81d2, OnTextureFitAll)
  ON_COMMAND(0x8131, OnSelectionTextureSnapInc)
  ON_COMMAND(0x8133, OnTexRotateClockwise)
  ON_COMMAND(0x8134, OnTexRotateCounterCW)
  ON_COMMAND(0x813a, OnTexShiftDown)
  ON_COMMAND(0x8137, OnTexShiftLeft)
  ON_COMMAND(0x8138, OnTexShiftRight)
  ON_COMMAND(0x8139, OnTexShiftUp)
  ON_COMMAND(0x813b, OnGridNext)
  ON_COMMAND(0x813c, OnGridPrev)
  ON_COMMAND(0x802c, OnTextureReplaceall)
  ON_COMMAND(0x81b4, OnTextureRefresh)
  ON_COMMAND(0x802e, OnScalelockX)
  ON_COMMAND(0x802f, OnScalelockY)
  ON_COMMAND(0x8030, OnScalelockZ)
  ON_COMMAND(0x802d, OnSelectMousescale)
  ON_COMMAND(0x8031, OnViewCubicclipping)
  ON_COMMAND(0x8032, OnFileProjectsettings)
  ON_COMMAND(0x8179, OnLightShiftUp)
  ON_COMMAND(0x817a, OnLightShiftDown)
  ON_COMMAND(0x8198, OnCylinderHeightUp)
  ON_COMMAND(0x8199, OnCylinderHeightDown)
  ON_COMMAND(0x817e, OnAssociateEntities)
  ON_COMMAND(0x817f, OnDisassociateEntities)
  ON_COMMAND(0x8180, OnSelectedAssociated)
  ON_COMMAND(0x817b, OnOverBrightShiftUp)
  ON_COMMAND(0x817c, OnOverBrightShiftDown)
  ON_COMMAND(0x8034, OnViewCubein)
  ON_COMMAND(0x8033, OnViewCubeout)
  ON_COMMAND(0x803b, OnFileSaveregion)
  ON_UPDATE_COMMAND_UI(0x803b, OnUpdateFileSaveregion)
  ON_COMMAND(0x803d, OnSelectionMovedown)
  ON_COMMAND(0x803f, OnSelectionMoveup)
  ON_COMMAND(0x803e, OnToolbarMain)
  ON_COMMAND(0x8040, OnToolbarTexture)
  ON_COMMAND(0x813f, OnSelectionPrint)
  ON_COMMAND(0x8041, OnBrushMakecone)
  ON_COMMAND(0x8043, OnToggleLockRotations)
  ON_COMMAND(0x804c, OnFileImportmap)
  ON_COMMAND(0x804d, OnFileExportmap)
  ON_COMMAND(0x819a, OnDistanceBetweenEntities)
  ON_COMMAND(0x819b, OnTurnTerrainEdges)
  ON_COMMAND(0x8052, OnSelectionSelectNudgedown)
  ON_COMMAND(0x804f, OnSelectionSelectNudgeleft)
  ON_COMMAND(0x8050, OnSelectionSelectNudgeright)
  ON_COMMAND(0x8051, OnSelectionSelectNudgeup)
  ON_WM_SYSKEYDOWN()
  ON_COMMAND(0x8054, OnDontselectcurve)
  ON_COMMAND(0x8056, OnDynamicLighting)
  ON_COMMAND(0x8058, OnCurveSimplepatchmesh)
  ON_COMMAND(0x80ab, OnCurveSimpleterrainpatch)
  ON_COMMAND(0x80a8, OnToggleCameraMovementMode)
  ON_COMMAND(0x8172, OnToggleTextureAlphaRendering)
  ON_COMMAND(0x8176, OnDisableSelectionOfEntities)
  ON_COMMAND(0x8191, OnDisableSelectionOfSky)
  ON_COMMAND(0x8178, OnToggleDrawSurfs)
  ON_COMMAND(0x81b6, OnForceZeroDropHeight)
  ON_COMMAND(0x8183, OnTolerantWeld)
  ON_COMMAND(0x81b7, OnVertSnapModel)
  ON_COMMAND(0x81b8, OnVertSnapBrush)
  ON_COMMAND(0x81b9, OnVertSnapPrefab)
  ON_COMMAND(0x8192, OnRedistPatchPoints)
  ON_COMMAND(0x8187, OnPlantModel)
  ON_COMMAND(0x8184, OnSelectableModels)
  ON_COMMAND(0x8154, OnCenter2DOnCamera)
  ON_COMMAND(0x8059, OnPatchWireframe)
  ON_COMMAND(0x805c, OnCurvePatchcone)
  ON_COMMAND(0x805b, OnCurvePatchtube)
  ON_COMMAND(0x805a, OnPatchWeld)
  ON_COMMAND(0x805e, OnCurvePatchbevel)
  ON_COMMAND(0x805d, OnCurvePatchendcap)
  ON_COMMAND(0x8060, OnCurvePatchinvertedbevel)
  ON_COMMAND(0x805f, OnCurvePatchinvertedendcap)
  ON_COMMAND(0x8061, OnPatchDrilldown)
  ON_COMMAND(0x8064, OnCurveInsertcolumnSingle)
  ON_COMMAND(0x8063, OnCurveInsertrowSingle)
  ON_COMMAND(0x8066, OnCurveDeletecolumnSingle)
  ON_COMMAND(0x8065, OnCurveDeleterowSingle)
  ON_COMMAND(0x8069, OnCurveInsertAddcolumn)
  ON_COMMAND(0x806b, OnCurveInsertAddrow)
  ON_COMMAND(0x806a, OnCurveInsertcolumn)
  ON_COMMAND(0x806c, OnCurveInsertrow)
  ON_COMMAND(0x8071, OnCurveNegative)
  ON_COMMAND(0x8083, OnCurveNegativeTextureX)
  ON_COMMAND(0x8087, OnCurveNegativeTextureY)
  ON_COMMAND(0x806d, OnCurveDeleteFirstcolumn)
  ON_COMMAND(0x806f, OnCurveDeleteFirstrow)
  ON_COMMAND(0x806e, OnCurveDeleteLastcolumn)
  ON_COMMAND(0x8070, OnCurveDeleteLastrow)
  ON_COMMAND(0x8072, OnPatchBend)
  ON_COMMAND(0x8068, OnPatchRedisperse)
  ON_COMMAND(0x8142, OnPatchEnter)
  ON_COMMAND(0x8141, OnPatchTab)
  ON_COMMAND(0x8073, OnCurvePatchdensetube)
  ON_COMMAND(0x8074, OnCurvePatchverydensetube)
  ON_COMMAND(0x8075, OnCurveCap)
  ON_COMMAND(0x8079, OnCurveRedisperseCols)
  ON_COMMAND(0x8078, OnCurveRedisperseRows)
  ON_COMMAND(0x81bd, OnDropPatchVertices)
  ON_COMMAND(0x807a, OnPatchNaturalize)
  ON_COMMAND(0x8143, OnPatchSnapToGrid)
  ON_COMMAND(0x807b, OnCurvePatchsquare)
  ON_COMMAND(0x8082, OnTexturesScale10)
  ON_COMMAND(0x807f, OnTexturesScale100)
  ON_COMMAND(0x807e, OnTexturesScale200)
  ON_COMMAND(0x8081, OnTexturesScale25)
  ON_COMMAND(0x8080, OnTexturesScale50)
  ON_COMMAND(0x8181, OnAddTerrainRowColumn)
  ON_COMMAND(0x81a8, ExtrudeTerrainRow2)
  ON_COMMAND(0x8182, OnRemoveTerrainRowColumn)
  ON_COMMAND(0x8186, OnSplitPatch)
  ON_COMMAND(0x8088, OnCurveThicken)
  ON_COMMAND(0x8089, OnCurveCyclecap)
  ON_COMMAND(0x808a, OnCurveMatrixTranspose)
  ON_COMMAND(0x8093, OnShowEntities)
  ON_COMMAND(0x808d, OnViewEntitiesasBoundingbox)
  ON_COMMAND(0x8090, OnViewEntitiesasSelectedskinned)
  ON_COMMAND(0x808f, OnViewEntitiesasSelectedwireframe)
  ON_COMMAND(0x8091, OnViewEntitiesasSkinned)
  ON_COMMAND(0x8092, OnViewEntitiesasSkinnedandboxed)
  ON_COMMAND(0x8094, OnViewEntitiesasWireframe)
  ON_COMMAND(0x80cd, OnTexturesShowall)
  ON_COMMAND(0x8144, OnPatchInspector)
  ON_COMMAND(0x8145, OnSelectAllOfType)
  ON_COMMAND(0x81bc, OnSelectAllOfTypeRecursive)
  ON_COMMAND(0x8174, ToggleLockPatchVertMode)
  ON_COMMAND(0x8173, ToggleUnlockPatchVertMode)
  ON_COMMAND(0x8175, OnCycleTerrainEdge)
  ON_COMMAND(0x8099, OnCurveSquareEndcap)
  ON_COMMAND(0x8098, OnCurveSquareBevel)
  ON_COMMAND(0x807c, OnBrushPrimitivesSphere)
  ON_COMMAND(0x814c, OnViewCrosshair)
  ON_COMMAND(0x809b, OnHideSelected)
  ON_COMMAND(0x80a6, OnHideUnselected)
  ON_COMMAND(0x809c, OnShowHidden)
  ON_COMMAND(0x8150, OnFilterDlg)
  ON_COMMAND(0x80ac, OnSplinesMode)
  ON_COMMAND(0x80ad, OnSplineLoad)
  ON_COMMAND(0x80ae, OnSplineSave)
  ON_COMMAND(0x80af, OnCameraInspector)
  ON_COMMAND(0x80b0, OnSplineTest)
  ON_COMMAND(0x80b1, OnCameraInterpolated)
  ON_COMMAND(0x80b2, OnCameraSpline)
  ON_COMMAND(0x80b3, OnCameraFixed)
  ON_WM_MOUSEWHEEL()
  ON_COMMAND(0x8155, OnFilterWorld)
  ON_COMMAND(0x8156, OnFilterEntities)
  ON_COMMAND(0x8157, OnFilterCurves)
  ON_COMMAND(0x8158, OnFilterTranslucent)
  ON_COMMAND(0x8159, OnFilterWater)
  ON_COMMAND(0x815a, OnFilterCaulk)
  ON_COMMAND(0x815b, OnFilterClip)
  ON_COMMAND(0x815c, OnFilterConnections)
  ON_COMMAND(0x815d, OnFilterPathNodes)
  ON_COMMAND(0xc1, OnFilterPortals)
  ON_COMMAND(0xc2, OnFilterActionNodes)
  ON_COMMAND(0xcd, OnFilterDecals)
  ON_COMMAND(0xe3, OnFilterNonDecals)
  ON_COMMAND(0x815e, OnFilterLights)
  ON_COMMAND(0x815f, OnFilterDetail)
  ON_COMMAND(0xc7, OnFilterWeaponClip)
  ON_COMMAND(0xcf, OnFilterNonColliding)
  ON_COMMAND(0x8160, OnFilterHintSkip)
  ON_COMMAND(0x8161, OnFilterEntityModels)
  ON_COMMAND(0x8163, OnFilterTriggers)
  ON_COMMAND(0x81b0, OnFilterMantle)
  ON_COMMAND(0x81b5, OnFilterBCSTriggers)
  ON_COMMAND(0x81d4, OnFilterEscort)
  ON_COMMAND(0x81dc, OnFilterKill)
  ON_COMMAND(0x81d7, OnFilterSpawner)
  ON_COMMAND(0x81d9, OnFilterStopSpawn)
  ON_COMMAND(0x81da, OnFilterFriendly)
  ON_COMMAND(0x81db, OnFilterAmbient)
  ON_COMMAND(0x8164, OnFilterTerrain)
  ON_COMMAND(0x8165, OnFilterSky)
  ON_COMMAND(0x8166, OnFilterStaticModels)
  ON_COMMAND(0x8167, OnFilterStructural)
  ON_COMMAND(0x8169, OnFilterNames)
  ON_COMMAND(0xd7, OnFilterAI)
  ON_COMMAND(0xdb, OnFilterMisc)
  ON_COMMAND(0xdc, OnFilterFuncs)
  ON_COMMAND(0xdd, OnFilterInfo)
  ON_COMMAND(0xde, OnFilterWeapons)
  ON_COMMAND(0xdf, OnFilterAmmoItems)
  ON_COMMAND(0x8096, OnFilterAngles)
  ON_COMMAND(0x8115, OnFilterBlocks)
  ON_COMMAND(0x80e5, OnFilterCoordinates)
  ON_COMMAND(0x81ae, OnFilterGoalVolumes)
  ON_COMMAND(0x816a, OnAdvancedEditDlg)
  ON_COMMAND(0x816f, OnTextureFlipX)
  ON_COMMAND(0x8170, OnTextureFlipY)
  ON_COMMAND(0x819e, OnRotateTexture90)
  ON_COMMAND(0x8195, OnPrefabEnter)
  ON_COMMAND(0x8196, OnPrefabLeave)
  ON_COMMAND(0x819f, OnDropSelected)
  ON_COMMAND(0x81ab, OnOrientToFloor)
  ON_COMMAND(0x81af, OnVertexEditDlg)
  ON_COMMAND(0x81ca, OnTextureFilterNearest)
  ON_COMMAND(0x81cb, OnTextureFilterLinear)
  ON_COMMAND(0x81cc, OnTextureFilterBilinear)
  ON_COMMAND(0x81cd, OnTextureFilterTrilinear)
  ON_COMMAND(0x81ce, OnTextureFilterAnisotropic)
  ON_COMMAND(0x81d6, OnEditLayerCycle)
  ON_COMMAND(0x81d0, OnRenderMethodMaterial)
  ON_COMMAND(0x81d1, OnRenderMethodLightmap)
  ON_COMMAND_RANGE(0xea60, 0xeb5f, OnFilterUsage)
  ON_COMMAND_RANGE(0xeb60, 0xec5f, OnFilterLocale)
  ON_COMMAND_RANGE(0xec60, 0xed5f, OnFilterSurfaceType)
  ON_COMMAND_RANGE(0x1f40, 0x1f49, OnMru)
  ON_COMMAND_RANGE(0x80df, 0x80e2, OnTextureRenderMode)
  ON_COMMAND_RANGE(0x8116, 0x811e, OnGridSize)
  ON_MESSAGE(WM_DISPLAYCHANGE, OnDisplayChange)
END_MESSAGE_MAP()

LRESULT CMainFrame::OnDisplayChange(WPARAM a0, LPARAM a1) { return 0; }
extern "C" void MainFrm_Stub1() {}

CMainFrame::CMainFrame()
{
  m_bDoLoop = false;
  m_bInitDone = false;
  m_pXYWnd = NULL;
  m_pCamWnd = NULL;
  m_pTexWnd = NULL;
  m_pZWnd = NULL;
  m_pEditWnd = NULL;
  m_pActiveXY = NULL;
  m_bCamPreview = true;
  g_pParentWnd = this;
}

CMainFrame::~CMainFrame()
{
}

// 0x004114f0
// Q3Radiant HandlePopup
void HandlePopup(CWnd *pWnd, UINT nID)
{
  CPoint ptMouse;
  ::GetCursorPos(&ptMouse);
  CMenu menu;
  menu.LoadMenu(nID);
  CMenu *pMenu = menu.GetSubMenu(0);
  pMenu->TrackPopupMenu(TPM_RIGHTBUTTON, ptMouse.x, ptMouse.y, pWnd);
  menu.DestroyMenu();
  pWnd->SetFocus();
}

void CMainFrame::OnParentNotify(UINT message, LPARAM lParam) {}

// Q3Radiant SetButtonMenuStates (this in eax)
void CMainFrame::SetButtonMenuStates()
{
#define UNCHECK_EXCLUDE(var, mask, id) if (g_qeglobals.var & (mask)) pMenu->CheckMenuItem(id, MF_BYCOMMAND | MF_UNCHECKED)
  CMenu *pMenu = GetMenu();
  if (pMenu)
  {
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x10, 0x8155);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x2, 0x80f9);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x80, 0x8157);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x10000000, 0x8158);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x8, 0x8159);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x2000, 0x815a);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x20, 0x815b);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x4, 0x815c);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x1, 0x815e);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x40, 0x815f);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x1000, 0x8160);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x40000000, 0x8161);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x800000, 0x8163);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x8000, 0x8164);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x8000000, 0x8165);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x80000000, 0x81b0);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x200, 0x81b5);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x800, 0x81d4);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x1000, 0x81dc);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x2000, 0x81d7);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x4000, 0x81d9);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x8000, 0x81da);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x10000, 0x81db);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x80000, 0x8166);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x20000000, 0x8167);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x2000000, 0xc7);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x4000, 0x8096);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x20000, 0xd7);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x1000000, 0xdb);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x200000, 0xdc);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x40000, 0xdd);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x100000, 0xde);
    UNCHECK_EXCLUDE(d_savedinfo.exclude, 0x10000, 0xdf);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x10, 0xcf);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x1, 0x815d);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x2, 0xc1);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x4, 0xc2);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x8, 0xcd);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x400, 0xe3);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x20, 0x8169);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x40, 0x8115);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x80, 0x80e5);
    UNCHECK_EXCLUDE(d_savedinfo.exclude2, 0x100, 0x81ae);
    pMenu->CheckMenuItem(0x8011, MF_BYCOMMAND | (g_PrefsDlg.m_bTextureLock ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8043, MF_BYCOMMAND | (g_PrefsDlg.m_bRotateLock ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x81d5, MF_BYCOMMAND | (g_PrefsDlg.m_bLightmapLock ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8031, MF_BYCOMMAND | (g_PrefsDlg.m_bCubicClipping ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8019, MF_BYCOMMAND | (g_PrefsDlg.m_bNoClamp ? MF_UNCHECKED : MF_CHECKED));
    if (m_wndToolBar.GetSafeHwnd())
    {
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8031, g_PrefsDlg.m_bCubicClipping ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8059, g_PrefsDlg.m_bPatchWireframe ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x805a, g_PrefsDlg.m_bPatchWeld ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8061, g_PrefsDlg.m_bPatchDrillDown ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8178, g_PrefsDlg.m_bDrawToggle ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8183, g_PrefsDlg.m_bTolerantWeld ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8187, g_PrefsDlg.m_bDropModel ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x81ab, g_PrefsDlg.m_bOrientModel ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8184, g_PrefsDlg.m_bModelSelection ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8176, g_PrefsDlg.m_bEntitiesOff ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x8191, g_PrefsDlg.m_bSkyBrushOff ? TRUE : FALSE);
      m_wndToolBar.GetToolBarCtrl().CheckButton(0x81b6, g_PrefsDlg.m_bForceZeroDropHeight ? TRUE : FALSE);
    }
    int id;
    switch (g_PrefsDlg.m_nTextureScale)
    {
    case 10:
      id = 0x8082;
      break;
    case 25:
      id = 0x8081;
      break;
    case 50:
      id = 0x8080;
      break;
    case 200:
      id = 0x807e;
      break;
    default:
      id = 0x807f;
      break;
    }
    CheckTextureScale(id);
  }
  if (g_qeglobals.d_project_entity)
  {
    FillTextureMenu();
    LoadMruInReg(g_qeglobals.d_lpMruMenu, "Software\\iw\\CoD2Radiant\\MRU");
    PlaceMenuMRUItem(g_qeglobals.d_lpMruMenu, ::GetSubMenu(::GetMenu(GetSafeHwnd()), 0), 0x80b7);
  }
#undef UNCHECK_EXCLUDE
}

// Q3Radiant ShowMenuItemKeyBindings: appends the bound key to each menu item text
void CMainFrame::ShowMenuItemKeyBindings(HMENU hMenu)
{
  int i, j;
  char key[1024], *ptr;
  MENUITEMINFO MenuItemInfo;

  for (i = 0; i < g_nCommandCount; i++)
  {
    memset(&MenuItemInfo, 0, sizeof(MENUITEMINFO));
    MenuItemInfo.cbSize = sizeof(MENUITEMINFO);
    MenuItemInfo.fMask = MIIM_TYPE;
    MenuItemInfo.dwTypeData = key;
    MenuItemInfo.cch = sizeof(key);
    if (!GetMenuItemInfo(hMenu, g_Commands[i].m_nCommand, FALSE, &MenuItemInfo))
      continue;
    if (MenuItemInfo.fType != MFT_STRING)
      continue;
    ptr = strchr(key, '\t');
    if (ptr) *ptr = '\0';
    strcat(key, "\t");
    if (g_Commands[i].m_nModifiers)
    {
      if (g_Commands[i].m_nModifiers & RAD_SHIFT)
        strcat(key, "Shift-");
      if (g_Commands[i].m_nModifiers & RAD_ALT)
        strcat(key, "Alt-");
      if (g_Commands[i].m_nModifiers & RAD_CONTROL)
        strcat(key, "Ctrl-");
    }
    for (j = 0; j < g_nKeyCount; j++)
    {
      if (g_Commands[i].m_nKey == g_Keys[j].m_nVKKey)
      {
        strcat(key, g_Keys[j].m_strName);
        break;
      }
    }
    if (j >= g_nKeyCount)
    {
      sprintf(&key[strlen(key)], "%c", g_Commands[i].m_nKey);
    }
    memset(&MenuItemInfo, 0, sizeof(MENUITEMINFO));
    MenuItemInfo.cbSize = sizeof(MENUITEMINFO);
    MenuItemInfo.fMask = MIIM_TYPE;
    MenuItemInfo.fType = MFT_STRING;
    MenuItemInfo.dwTypeData = key;
    MenuItemInfo.cch = strlen(key);
    SetMenuItemInfo(hMenu, g_Commands[i].m_nCommand, FALSE, &MenuItemInfo);
  }
}

// 0x00412060: runs a "+Command" argument; returns how many arguments it used
int RunCommandArg(char **arg)
{
  if (**arg == '+')
  {
    const char *name = *arg + 1;
    for (int i = 0; i < g_nCommandCount; i++)
    {
      if (!stricmp(g_Commands[i].m_strCommand, name))
      {
        AfxGetMainWnd()->SendMessage(WM_COMMAND, g_Commands[i].m_nCommand, 0);
        return 1;
      }
    }
  }
  return 0;
}


// 0x004120e0: loads the maps and runs the "+Command" switches given on the command line
void RunCommandLine(const char *cmdLine)
{
  char *argv[128];
  char buf[0x10000];

  strncpy(buf, cmdLine, sizeof(buf));
  buf[sizeof(buf) - 1] = 0;
  int argc = ParseCommandLine(buf, argv, 128);
#line 1093
  assert(argc >= 1);
  int n;
  for (int i = 1; i < argc; i += n)
  {
    n = RunCommandArg(&argv[i]);
    if (!n)
    {
      n = 1;
      const char *ext = Com_GetExtensionSubString(argv[1]);
      if (!stricmp(ext, ".map"))
        Map_LoadFile(argv[1]);
    }
  }
}


int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
  char *pBuffer = g_strAppPath.GetBufferSetLength(_MAX_PATH + 1);
  int nResult = ::GetModuleFileName(NULL, pBuffer, _MAX_PATH);
#line 1114
  assert(nResult != 0);
  pBuffer[g_strAppPath.ReverseFind('\\') + 1] = '\0';
  g_strAppPath.ReleaseBuffer();

  InitCommonControls();
  g_qeglobals.d_hInstance = AfxGetInstanceHandle();
  MFCCreate(AfxGetInstanceHandle());

  if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
    return -1;

  UINT nStyle;
  UINT nID = 152;
  if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC) ||
      !m_wndToolBar.LoadToolBar(nID))
    return -1;

  if (!m_wndStatusBar.Create(this) ||
      !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT)))
    return -1;

  SL_Restart();
  R_NoiseInit();

  m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
  EnableDocking(CBRS_ALIGN_ANY);
  DockControlBar(&m_wndToolBar);

  int nImage;
  int nIndex = m_wndToolBar.CommandToIndex(0x8008);
  if (nIndex >= 0)
  {
    m_wndToolBar.GetButtonInfo(nIndex, nID, nStyle, nImage);
    m_wndToolBar.SetButtonInfo(nIndex, nID, TBBS_CHECKBOX, nImage);
    m_wndToolBar.GetToolBarCtrl().CheckButton(nID);
  }
  m_bCamPreview = true;

#define CHECKBOX(id) \
  nIndex = m_wndToolBar.CommandToIndex(id); \
  if (nIndex >= 0) \
  { \
    m_wndToolBar.GetButtonInfo(nIndex, nID, nStyle, nImage); \
    m_wndToolBar.SetButtonInfo(nIndex, nID, TBBS_CHECKBOX, nImage); \
  }
#define CHECKBOX_SET(id, b) \
  nIndex = m_wndToolBar.CommandToIndex(id); \
  if (nIndex >= 0) \
  { \
    m_wndToolBar.GetButtonInfo(nIndex, nID, nStyle, nImage); \
    m_wndToolBar.SetButtonInfo(nIndex, nID, TBBS_CHECKBOX, nImage); \
    m_wndToolBar.GetToolBarCtrl().CheckButton(id, b); \
  }
  CHECKBOX(0x8031)
  CHECKBOX(0x80f9)
  CHECKBOX(0x800f)
  CHECKBOX(0x802a)
  CHECKBOX(0x802d)
  CHECKBOX_SET(0x802e, FALSE)
  CHECKBOX_SET(0x802f, FALSE)
  CHECKBOX_SET(0x8030, FALSE)
  CHECKBOX(0x8054)
  CHECKBOX_SET(0x8057, TRUE)
  CHECKBOX_SET(0x805a, TRUE)
  CHECKBOX_SET(0x8061, TRUE)
  CHECKBOX(0x8072)
  CHECKBOX(0x8068)
#undef CHECKBOX
#undef CHECKBOX_SET
  m_wndToolBar.GetToolBarCtrl().CheckButton(0x80a8, g_PrefsDlg.m_bCameraMode != 0);
  m_wndToolBar.GetToolBarCtrl().CheckButton(0x8172, g_PrefsDlg.m_bCameraMasked != 0);
  m_wndToolBar.GetToolBarCtrl().CheckButton(0x8019, g_PrefsDlg.m_bNoClamp == 0);
  g_nScaleHow = 0;

  g_pParentWnd->GetMenu()->DestroyMenu();
  HMENU hMenu = ::LoadMenu(AfxGetInstanceHandle(), MAKEINTRESOURCE(214));
  ::SetMenu(m_hWnd, hMenu);

  m_wndTextureBar.Create(this, 154, CBRS_BOTTOM, 7433);
  m_wndTextureBar.EnableDocking(CBRS_ALIGN_ANY);
  DockControlBar(&m_wndTextureBar);

  g_qeglobals.d_lpMruMenu = CreateMruMenuDefault();

  m_bAutoMenuEnable = FALSE;

  LoadCommandMap();
  ShowMenuItemKeyBindings(hMenu);

  CFont *pFont = new CFont();
  pFont->CreatePointFont(g_PrefsDlg.m_nStatusSize * 10, "Arial");
  m_wndStatusBar.SetFont(pFont);
  delete pFont;

  if (g_PrefsDlg.m_bRunBefore == FALSE)
  {
    g_PrefsDlg.m_bRunBefore = TRUE;
    g_PrefsDlg.SavePrefs();
  }
  else
  {
    if (g_PrefsDlg.m_bLoadLastMap && g_PrefsDlg.m_strLastMap.GetLength() > 0)
      Map_LoadFile(g_PrefsDlg.m_strLastMap.GetBuffer(0));
  }

  SetGridStatus();
  SetGridStatus();
  SetButtonMenuStates();
  SetEntityCheck();
  LoadBarState("RadiantToolBars2");
  if (!g_PrefsDlg.m_bTextureBar)
    ShowControlBar(&m_wndTextureBar, FALSE, TRUE);
  else
    ShowControlBar(&m_wndTextureBar, TRUE, TRUE);

  ShowControlBar(&m_wndToolBar, (m_wndToolBar.GetStyle() & WS_VISIBLE), TRUE);

  SetActiveXY(m_pXYWnd);
  m_pXYWnd->SetFocus();
  m_pXYWnd->BuildDropMenu();

  PostMessage(WM_KEYDOWN, 'O', NULL);

  g_qeglobals.d_orient.axis[0][0] = 1.0f;
  g_qeglobals.d_orient.axis[0][1] = 0.0f;
  g_qeglobals.d_orient.axis[0][2] = 0.0f;
  g_qeglobals.d_orient.axis[1][0] = 0.0f;
  g_qeglobals.d_orient.axis[1][1] = 1.0f;
  g_qeglobals.d_orient.axis[1][2] = 0.0f;
  g_qeglobals.d_orient.axis[2][0] = 0.0f;
  g_qeglobals.d_orient.axis[2][1] = 0.0f;
  g_qeglobals.d_orient.axis[2][2] = 1.0f;
  g_qeglobals.d_orient.origin[0] = 0.0f;
  g_qeglobals.d_orient.origin[1] = 0.0f;
  g_qeglobals.d_orient.origin[2] = 0.0f;

  RunCommandLine(AfxGetApp()->m_lpCmdLine);
  return 0;
}


// 0x00412a90 (861 B): LoadCommandMap
void LoadCommandMap()
{
  CString strINI;
  CString &strCommands = g_PrefsDlg.m_strUserPath;
  if (strCommands.GetLength() > 0)
  {
    strINI = strCommands;
  }
  else
  {
    strINI = g_strAppPath;
    strINI += "\\radiant.ini";
  }

  for (int i = 0; i < g_nCommandCount; i++)
  {
    char cBuff[1024];
    if ((int)GetPrivateProfileString("Commands", g_Commands[i].m_strCommand, "", cBuff, 1024, strINI) > 0)
    {
      CString str(cBuff);
      str.TrimLeft();
      str.TrimRight();
      int nPos = str.Find("+alt");
      g_Commands[i].m_nModifiers = 0;
      if (nPos >= 0)
      {
        g_Commands[i].m_nModifiers |= RAD_ALT;
        FindReplace(str, "+alt", "");
      }
      if (str.Find("+ctrl") >= 0)
      {
        g_Commands[i].m_nModifiers |= RAD_CONTROL;
        FindReplace(str, "+ctrl", "");
      }
      if (str.Find("+shift") >= 0)
      {
        g_Commands[i].m_nModifiers |= RAD_SHIFT;
        FindReplace(str, "+shift", "");
      }
      str.TrimLeft();
      str.TrimRight();
      str.MakeUpper();
      if (str.GetLength() == 1 && isalnum(str.GetAt(0)))
      {
        g_Commands[i].m_nKey = str.GetAt(0) & 0x7f;
      }
      else
      {
        for (int j = 0; j < g_nKeyCount; j++)
        {
          if (str.CompareNoCase(g_Keys[j].m_strName) == 0)
          {
            g_Commands[i].m_nKey = g_Keys[j].m_nVKKey;
            break;
          }
        }
      }
    }
  }
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT &cs)
{
  return CFrameWnd::PreCreateWindow(cs);
}





void CMainFrame::CreateQEChildren()
{
  bool bProjectLoaded = false;
  char *argv[32];
  char cmdLine[0x10000];

  strncpy(cmdLine, AfxGetApp()->m_lpCmdLine, sizeof(cmdLine));
  cmdLine[sizeof(cmdLine) - 1] = bProjectLoaded;
  if (ParseCommandLine(cmdLine, argv, 32) > 1)
  {
    const char *ext = Com_GetExtensionSubString(argv[1]);
    if (!stricmp(ext, ".prj"))
      bProjectLoaded = QE_LoadProject(argv[1]);
  }

  if (!bProjectLoaded)
  {
    if (g_PrefsDlg.m_bLoadLast && g_PrefsDlg.m_strLastProject.GetLength() > 0)
      bProjectLoaded = QE_LoadProject(g_PrefsDlg.m_strLastProject.GetBuffer(0));
  }
  if (!bProjectLoaded)
  {
    CFileDialog dlgFile(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "CoD2Radiant Project files( *.prj )|*.prj||", this);
    if (dlgFile.DoModal() == IDOK)
      bProjectLoaded = QE_LoadProject(dlgFile.GetPathName().GetBuffer(0));
  }
  if (!bProjectLoaded)
    QE_Error("Unable to load project file. It was unavailable in the scripts path and the default could not be found");

  g_qeglobals.d_gridsize = 8;
  g_qeglobals.d_showgrid = 1;
  z.origin[0] = 0;
  z.origin[1] = 20.0f;
  z.origin[2] = 46.0f;
  z.scale = 1.0f;
  Sys_Printf("Entering message loop\n");
  m_bDoLoop = true;
  SetTimer(1, 1000, NULL);
}

BOOL CMainFrame::OnCommand(WPARAM wParam, LPARAM lParam)
{
  return CFrameWnd::OnCommand(wParam, lParam);
}

LRESULT CMainFrame::DefWindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
  RoutineProcessing();
  return CFrameWnd::DefWindowProc(message, wParam, lParam);
}


void CMainFrame::RoutineProcessing()
{
  if (m_bDoLoop)
  {
    if (g_qeglobals.d_oldtime == 0.0)
      g_qeglobals.d_oldtime = 0.0;
    if (g_qeglobals.d_frametime == 0.0)
      g_qeglobals.d_frametime = 0.0;
    double time = Sys_DoubleTime();
    double delta = time - g_qeglobals.d_oldtime;
    g_qeglobals.d_oldtime = time;
    if (delta > 2.0)
      delta = 0.1;
    g_qeglobals.d_frametime = delta;
    if (delta > 0.2)
      delta = 0.2;
    if (m_pCamWnd)
      m_pCamWnd->Cam_MouseControl(delta);
    if (g_nUpdateBits)
    {
      int nBits = g_nUpdateBits;
      g_nUpdateBits = 0;
      UpdateWindows(nBits);
    }
  }
}

LRESULT CMainFrame::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
  return CFrameWnd::WindowProc(message, wParam, lParam);
}

bool MouseDown()
{
  if (::GetAsyncKeyState(VK_LBUTTON))
    return true;
  if (::GetAsyncKeyState(VK_RBUTTON))
    return true;
  if (::GetAsyncKeyState(VK_MBUTTON))
    return true;
  return false;
}

void CMainFrame::OnTimer(UINT nIDEvent)
{
  if (!MouseDown())
  {
    QE_CountBrushesAndUpdateStatusBar();
    QE_CheckAutoSave();
  }
}

// Q3Radiant LoadWindowPlacement
bool LoadWindowPlacement(const char *pszName, HWND hwnd)
{
  WINDOWPLACEMENT wp;
  wp.length = sizeof(wp);
  long lSize = sizeof(wp);
  if (LoadRegistryInfo(pszName, &wp, &lSize))
  {
    SetWindowPlacement(hwnd, &wp);
    return true;
  }
  return false;
}

// Q3Radiant SaveWindowPlacement
void SaveWindowPlacement(HWND hwnd, const char *pszName)
{
  WINDOWPLACEMENT wp;
  wp.length = sizeof(wp);
  if (GetWindowPlacement(hwnd, &wp))
    SaveRegistryInfo(pszName, &wp, sizeof(wp));
}

// 0x00413250 (1336 B)
struct SplitInfo { int m_nMin; int m_nCur; };

void CMainFrame::OnDestroy()
{
  KillTimer(1);
  Select_Deselect(1);
  SaveBarState("RadiantToolBars2");
  SaveMruInReg(g_qeglobals.d_lpMruMenu, "Software\\iw\\CoD2Radiant\\MRU");
  DeleteMruMenu(g_qeglobals.d_lpMruMenu);
  SaveWindowPlacement(GetSafeHwnd(), "Radiant::MainWindowPlace");
  if (m_nCurrentStyle == 0 || m_nCurrentStyle == 3)
  {
    SaveWindowState(m_wndSplit1.GetSafeHwnd(), "Radiant::Split");
    SaveWindowState(m_wndSplit2.GetSafeHwnd(), "Radiant::Split2");
    SaveWindowState(m_wndSplit3.GetSafeHwnd(), "Radiant::Split3");
    SplitInfo spinfo;
    m_wndSplit1.GetRowInfo(0, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split::Row_0", &spinfo, sizeof(spinfo));
    m_wndSplit1.GetRowInfo(1, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split::Row_1", &spinfo, sizeof(spinfo));
    m_wndSplit2.GetColumnInfo(0, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split2::Col_0", &spinfo, sizeof(spinfo));
    m_wndSplit2.GetColumnInfo(1, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split2::Col_1", &spinfo, sizeof(spinfo));
    m_wndSplit2.GetColumnInfo(2, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split2::Col_2", &spinfo, sizeof(spinfo));
    m_wndSplit3.GetRowInfo(0, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split3::Row_0", &spinfo, sizeof(spinfo));
    m_wndSplit3.GetRowInfo(1, spinfo.m_nCur, spinfo.m_nMin);
    SaveRegistryInfo("Radiant::Split3::Row_1", &spinfo, sizeof(spinfo));
  }
  else
  {
    SaveWindowPlacement(m_pXYWnd->GetSafeHwnd(), "xywindow");
    SaveWindowPlacement(m_pCamWnd->GetSafeHwnd(), "camerawindow");
    SaveWindowPlacement(m_pZWnd->GetSafeHwnd(), "zwindow");
    SaveWindowState(m_pTexWnd->GetSafeHwnd(), "texwindow");
    SaveWindowState(m_pEditWnd->GetSafeHwnd(), "editwindow");
  }
  if (m_pXYWnd->GetSafeHwnd())
    m_pXYWnd->SendMessage(WM_DESTROY, 0, 0);
  delete m_pXYWnd;
  m_pXYWnd = NULL;
  if (m_pZWnd->GetSafeHwnd())
    m_pZWnd->SendMessage(WM_DESTROY, 0, 0);
  delete m_pZWnd;
  m_pZWnd = NULL;
  if (m_pTexWnd->GetSafeHwnd())
    m_pTexWnd->SendMessage(WM_DESTROY, 0, 0);
  delete m_pTexWnd;
  m_pTexWnd = NULL;
  if (m_pEditWnd->GetSafeHwnd())
    m_pEditWnd->SendMessage(WM_DESTROY, 0, 0);
  delete m_pEditWnd;
  m_pEditWnd = NULL;
  if (m_pCamWnd->GetSafeHwnd())
    m_pCamWnd->SendMessage(WM_DESTROY, 0, 0);
  delete m_pCamWnd;
  m_pCamWnd = NULL;
  if (m_pFilterSettings->GetSafeHwnd())
    m_pFilterSettings->SendMessage(WM_DESTROY, 0, 0);
  delete m_pFilterSettings;
  m_pFilterSettings = NULL;
  if (g_pEdit)
  {
    if (g_pEdit->m_hWnd)
      ::SendMessage(g_pEdit->m_hWnd, WM_DESTROY, 0, 0);
    delete g_pEdit;
  }
  g_pEdit = NULL;
  SaveRegistryInfo("SavedInfo", &g_qeglobals.d_savedinfo, sizeof(g_qeglobals.d_savedinfo));
  if (strcmpi(currentmap, "unnamed.map") != 0)
  {
    g_PrefsDlg.m_strLastMap = currentmap;
    g_PrefsDlg.SavePrefs();
  }
  if (entityInsts.next)
  {
    while (entityInsts.next != &entityInsts)
      Entity_Free(entityInsts.next);
  }
  world_entity = NULL;
  for (entity_t *e = g_qeglobals.d_project_entity->next; e && e != g_qeglobals.d_project_entity; )
  {
    entity_t *next = e->next;
    EntityDef_Free(e);
    e = next;
  }
  EntityDef_Free(g_qeglobals.d_project_entity);
  g_qeglobals.d_project_entity = NULL;
  Undo_Clear();
  CleanUpEntities();
  Texture_FreeAll();
  CFrameWnd::OnDestroy();
}


// Q3Radiant CMainFrame::OnClose with ConfirmModified
void CMainFrame::OnClose()
{
  if (!ConfirmAllModified())
    return;
  CFrameWnd::OnClose();
}

// Q3Radiant CMainFrame::OnKeyUp: runs the command bound to a released key
void CMainFrame::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
  for (int i = 0; i < g_nCommandCount; i++)
  {
    if (g_Commands[i].m_nKey == nChar)
    {
      bool bGo = true;
      if (g_Commands[i].m_nModifiers & RAD_PRESS)
      {
        int nModifiers = g_Commands[i].m_nModifiers & ~RAD_PRESS;
        if (nModifiers)
        {
          if (nModifiers & RAD_ALT)
            if (!(GetKeyState(VK_MENU) & 0x8000))
              bGo = false;
          if (nModifiers & RAD_CONTROL)
            if (!(GetKeyState(VK_CONTROL) & 0x8000))
              bGo = false;
          if (nModifiers & RAD_SHIFT)
            if (!(GetKeyState(VK_SHIFT) & 0x8000))
              bGo = false;
        }
        else
        {
          if (GetKeyState(VK_MENU) & 0x8000)
            bGo = false;
          if (GetKeyState(VK_CONTROL) & 0x8000)
            bGo = false;
          if (GetKeyState(VK_SHIFT) & 0x8000)
            bGo = false;
        }
        if (bGo)
        {
          ::SendMessage(m_hWnd, WM_COMMAND, g_Commands[i].m_nCommand, 0);
          break;
        }
      }
    }
  }
}

// 0x004138c0
bool IsArrowKeyDown(int nChar)
{
  if (nChar == VK_UP || nChar == VK_LEFT || nChar == VK_RIGHT || nChar == VK_DOWN)
    return (bool)::GetAsyncKeyState(nChar);
  return true;
}

void CMainFrame::OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
  OnKeyDown(nChar, nRepCnt, nFlags);
}

// Q3Radiant CMainFrame::OnKeyDown: runs the command bound to a pressed key
void CMainFrame::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
  if (nChar == 0)
    return;
  for (int i = 0; i < g_nCommandCount; i++)
  {
    if (g_Commands[i].m_nKey == nChar)
    {
      unsigned int nState = 0;
      if (GetKeyState(VK_MENU) & 0x8000)
        nState |= RAD_ALT;
      if (GetKeyState(VK_CONTROL) & 0x8000)
        nState |= RAD_CONTROL;
      if (GetKeyState(VK_SHIFT) & 0x8000)
        nState |= RAD_SHIFT;
      if ((g_Commands[i].m_nModifiers & 0x7) == nState)
      {
        SendMessage(WM_COMMAND, g_Commands[i].m_nCommand, 0);
        if (nRepCnt == 0 && nFlags == 0)
          SendMessage(WM_COMMAND, g_Commands[i].m_nCommand, 0);
        return;
      }
    }
  }
  Default();
}

extern "C" void FilterSettings_UpdateChecks(CWnd *filterSettings);

// Q3Radiant CMainFrame::OnCreateClient: three layouts (3 splitters, QE4 floating, 4 pane)
BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext *pContext)
{
  g_qeglobals.d_hwndMain = GetSafeHwnd();
  g_qeglobals.d_hwndStatus = GetMessageBar()->GetSafeHwnd();

  m_nCurrentStyle = g_PrefsDlg.m_nView;

  CreateEntityWindow(AfxGetInstanceHandle());

  m_pFilterSettings = new CFilterSettings(NULL);
  ((CFilterSettings *)m_pFilterSettings)->Create(0xb4, this);
  g_qeglobals.d_hwndGroup = m_pFilterSettings->GetSafeHwnd();
  ::SetParent(g_qeglobals.d_hwndGroup, g_qeglobals.d_hwndEntity);
  m_pFilterSettings->ShowWindow(SW_SHOW);
  FilterSettings_UpdateChecks(m_pFilterSettings);

  if (!LoadWindowPlacement("Radiant::MainWindowPlace", GetSafeHwnd()))
    LoadWindowState("Radiant::MainWindow", GetSafeHwnd());

  ((CDialog *)&g_curveDialog)->Create(MAKEINTRESOURCE(0xbb));
  g_curveDialog.ShowWindow(SW_HIDE);
  ((CDialog *)&g_VertEditDlg)->Create(MAKEINTRESOURCE(0xe2));
  g_VertEditDlg.ShowWindow(SW_HIDE);
  ((CDialog *)&g_VehicleDlg)->Create(MAKEINTRESOURCE(0xe4));
  g_VehicleDlg.ShowWindow(SW_HIDE);
  ((CDialog *)&g_ModelDlg)->Create(MAKEINTRESOURCE(0xe5));
  g_ModelDlg.ShowWindow(SW_HIDE);

  CRect rect(5, 25, 100, 100);
  CRect rctParent;
  GetClientRect(rctParent);

  if (g_PrefsDlg.m_nView == 0 || g_PrefsDlg.m_nView == 3)
  {
    m_wndSplit1.CreateStatic(this, 2, 1);
    m_wndSplit2.CreateStatic(&m_wndSplit1, 1, 3);
    m_wndSplit3.CreateStatic(&m_wndSplit2, 2, 1);

    m_wndSplit1.CreateView(1, 0, RUNTIME_CLASS(CEditWnd), CSize(25, 100), pContext);
    g_pEdit = dynamic_cast<CEdit *>(m_wndSplit1.GetPane(1, 0));
    if (g_pEdit)
      g_qeglobals.d_hwndEdit = g_pEdit->GetSafeHwnd();

    m_wndSplit3.CreateView(0, 0, RUNTIME_CLASS(CCamWnd), CSize(25, 100), pContext);
    m_pCamWnd = dynamic_cast<CCamWnd *>(m_wndSplit3.GetPane(0, 0));

    m_wndSplit2.CreateView(0, 1, RUNTIME_CLASS(CXYWnd), CSize(25, 100), pContext);
    m_pXYWnd = dynamic_cast<CXYWnd *>(m_wndSplit2.GetPane(0, 1));
    m_pXYWnd->SetViewType(2);

    m_pCamWnd->SetXYFriend(m_pXYWnd);

    m_wndSplit2.CreateView(0, 2, RUNTIME_CLASS(CZWnd), CSize(25, 100), pContext);
    m_pZWnd = dynamic_cast<CZWnd *>(m_wndSplit2.GetPane(0, 2));

    m_wndSplit3.CreateView(1, 0, RUNTIME_CLASS(CTexWnd), CSize(25, 100), pContext);
    m_pTexWnd = dynamic_cast<CTexWnd *>(m_wndSplit3.GetPane(1, 0));

    CreateQEChildren();

    if (g_PrefsDlg.m_nView == 0)
    {
      // swap the left and right views
      CWnd *pRight = m_wndSplit2.GetPane(0, 2);
      long lRightID = ::GetWindowLong(pRight->GetSafeHwnd(), GWL_ID);
      long lLeftID = ::GetWindowLong(m_wndSplit3.GetSafeHwnd(), GWL_ID);
      ::SetWindowLong(pRight->GetSafeHwnd(), GWL_ID, lLeftID);
      ::SetWindowLong(m_wndSplit3.GetSafeHwnd(), GWL_ID, lRightID);
    }

    m_wndSplit1.SetRowInfo(0, rctParent.Height() * .85, 50);
    m_wndSplit1.SetRowInfo(1, rctParent.Height() * .15, 5);

    float fLeft = (g_PrefsDlg.m_nView == 0) ? .05 : .25;
    float fRight = (g_PrefsDlg.m_nView == 0) ? .25 : .05;
    int nMin1 = (g_PrefsDlg.m_nView == 0) ? 10 : 25;
    int nMin2 = (nMin1 == 10) ? 25 : 10;

    m_wndSplit2.SetColumnInfo(0, rctParent.Width() * fLeft, nMin1);
    m_wndSplit2.SetColumnInfo(1, rctParent.Width() * .70, 100);
    m_wndSplit2.SetColumnInfo(2, rctParent.Width() * fRight, nMin2);

    m_wndSplit3.SetRowInfo(1, (rctParent.Height() * .85) * .40, 15);
    m_wndSplit3.SetRowInfo(0, (rctParent.Height() * .85) * .60, 15);

    LoadWindowState("Radiant::Split", m_wndSplit1.GetSafeHwnd());
    LoadWindowState("Radiant::Split2", m_wndSplit2.GetSafeHwnd());
    LoadWindowState("Radiant::Split3", m_wndSplit3.GetSafeHwnd());
    ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);

    SplitInfo spinfo;
    long lSize = sizeof(spinfo);
    if (LoadRegistryInfo("Radiant::Split::Row_0", &spinfo, &lSize))
      m_wndSplit1.SetRowInfo(0, spinfo.m_nCur, spinfo.m_nMin);
    if (LoadRegistryInfo("Radiant::Split::Row_1", &spinfo, &lSize))
      m_wndSplit1.SetRowInfo(1, spinfo.m_nCur, spinfo.m_nMin);

    if (LoadRegistryInfo("Radiant::Split2::Col_0", &spinfo, &lSize))
      m_wndSplit2.SetColumnInfo(0, spinfo.m_nCur, spinfo.m_nMin);
    if (LoadRegistryInfo("Radiant::Split2::Col_1", &spinfo, &lSize))
      m_wndSplit2.SetColumnInfo(1, spinfo.m_nCur, spinfo.m_nMin);
    if (LoadRegistryInfo("Radiant::Split2::Col_2", &spinfo, &lSize))
      m_wndSplit2.SetColumnInfo(2, spinfo.m_nCur, spinfo.m_nMin);

    if (LoadRegistryInfo("Radiant::Split3::Row_0", &spinfo, &lSize))
      m_wndSplit3.SetRowInfo(0, spinfo.m_nCur, spinfo.m_nMin);
    if (LoadRegistryInfo("Radiant::Split3::Row_1", &spinfo, &lSize))
      m_wndSplit3.SetRowInfo(1, spinfo.m_nCur, spinfo.m_nMin);

    m_wndSplit1.RecalcLayout();
    m_wndSplit2.RecalcLayout();
    m_wndSplit3.RecalcLayout();
  }
  else if (g_PrefsDlg.m_nView == 1)
  {
    m_pCamWnd = new CCamWnd();
    m_pCamWnd->Create("QCamera", "", 0x56c70000, rect, this, 1234);

    m_pZWnd = new CZWnd();
    m_pZWnd->Create("QZ", "", 0x56c70000, rect, this, 1238);

    m_pXYWnd = new CXYWnd();
    m_pXYWnd->Create("QXY", "", 0x56c70000, rect, this, 1235);
    m_pXYWnd->SetViewType(2);

    m_pCamWnd->SetXYFriend(m_pXYWnd);

    m_pTexWnd = new CTexWnd();
    m_pTexWnd->Create("QTEX", "", 0x56000000, rect, this, 1239);
    ::SetParent(m_pTexWnd->GetSafeHwnd(), g_qeglobals.d_hwndEntity);

    LoadWindowPlacement("xywindow", m_pXYWnd->GetSafeHwnd());
    LoadWindowPlacement("camerawindow", m_pCamWnd->GetSafeHwnd());
    LoadWindowPlacement("zwindow", m_pZWnd->GetSafeHwnd());

    if (!g_PrefsDlg.m_bZVis)
      m_pZWnd->ShowWindow(SW_HIDE);

    CreateQEChildren();
  }
  else
  {
    m_wndSplit1.CreateStatic(this, 2, 2);

    m_wndSplit1.CreateView(0, 0, RUNTIME_CLASS(CCamWnd), CSize(25, 100), pContext);
    m_pCamWnd = dynamic_cast<CCamWnd *>(m_wndSplit1.GetPane(0, 0));

    m_wndSplit1.CreateView(0, 1, RUNTIME_CLASS(CXYWnd), CSize(25, 100), pContext);
    m_pXYWnd = dynamic_cast<CXYWnd *>(m_wndSplit1.GetPane(0, 1));
    m_pXYWnd->SetViewType(2);

    m_wndSplit1.CreateView(1, 0, RUNTIME_CLASS(CXYWnd), CSize(25, 100), pContext);
    m_wndSplit1.CreateView(1, 1, RUNTIME_CLASS(CXYWnd), CSize(25, 100), pContext);

    m_pCamWnd->SetXYFriend(m_pXYWnd);

    m_pTexWnd = new CTexWnd();
    m_pTexWnd->Create("QTEX", "", 0x56000000, rect, this, 1237);
    ::SetParent(m_pTexWnd->GetSafeHwnd(), g_qeglobals.d_hwndEntity);

    m_pZWnd = new CZWnd();
    m_pZWnd->Create("QZ", "", 0x56c70000, rect, this, 1236);
    m_pZWnd->ShowWindow(SW_HIDE);

    LoadWindowState("texwindow", m_pTexWnd->GetSafeHwnd());
    LoadWindowState("editwindow", m_pEditWnd->GetSafeHwnd());
    ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);

    CreateQEChildren();

    CRect rctParent;
    GetClientRect(rctParent);

    m_wndSplit1.SetRowInfo(0, rctParent.Height() * .5, 50);
    m_wndSplit1.SetRowInfo(1, rctParent.Height() * .5, 50);

    m_wndSplit1.SetColumnInfo(0, rctParent.Width() * .5, 50);
    m_wndSplit1.SetColumnInfo(1, rctParent.Width() * .5, 50);

    LoadWindowState("Radiant::SplitSPLIT", m_wndSplit1.GetSafeHwnd());

    m_wndSplit1.RecalcLayout();
  }

  if (g_pEdit)
    g_pEdit->SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(DEFAULT_GUI_FONT), TRUE);

  if (m_pXYWnd)
    m_pXYWnd->SetActive(true);
  m_bInitDone = true;
  Texture_SetMode(g_qeglobals.d_savedinfo.iTexMenu);

  return TRUE;
}
CRect g_rctOld(0,0,0,0);
// 0x00414730: keep the status panes and the three splitters in proportion on resize
void CMainFrame::OnSize(UINT nType, int cx, int cy)
{
  CFrameWnd::OnSize(nType, cx, cy);

  CRect rctParent;
  GetClientRect(rctParent);

  UINT nID;
  UINT nStyle;
  int nWidth;
  if (m_wndStatusBar.GetSafeHwnd())
  {
    m_wndStatusBar.GetPaneInfo(0, nID, nStyle, nWidth);
    m_wndStatusBar.SetPaneInfo(0, nID, nStyle, rctParent.Width() * .19);
    m_wndStatusBar.GetPaneInfo(1, nID, nStyle, nWidth);
    m_wndStatusBar.SetPaneInfo(1, nID, nStyle, rctParent.Width() * .19);
    m_wndStatusBar.GetPaneInfo(2, nID, nStyle, nWidth);
    m_wndStatusBar.SetPaneInfo(2, nID, nStyle, rctParent.Width() * .19);
    m_wndStatusBar.GetPaneInfo(3, nID, nStyle, nWidth);
    m_wndStatusBar.SetPaneInfo(3, nID, nStyle, rctParent.Width() * .19);
    m_wndStatusBar.GetPaneInfo(4, nID, nStyle, nWidth);
    m_wndStatusBar.SetPaneInfo(4, nID, nStyle, rctParent.Width() * .13);
    m_wndStatusBar.GetPaneInfo(5, nID, nStyle, nWidth);
    m_wndStatusBar.SetPaneInfo(5, nID, nStyle, rctParent.Width() * .01);
  }

  if (nType == SIZE_RESTORED && m_bInitDone && g_rctOld.Width() > 0)
  {
    if (m_nCurrentStyle == 0 || m_nCurrentStyle == 3)
    {
      SplitInfo spinfo;
      m_wndSplit1.GetRowInfo(0, spinfo.m_nCur, spinfo.m_nMin);
      float fpc1 = (float)spinfo.m_nCur / g_rctOld.Height();
      m_wndSplit1.GetRowInfo(1, spinfo.m_nCur, spinfo.m_nMin);
      float fpc2 = (float)spinfo.m_nCur / g_rctOld.Height();
      m_wndSplit2.GetColumnInfo(0, spinfo.m_nCur, spinfo.m_nMin);
      float fpc3 = (float)spinfo.m_nCur / g_rctOld.Width();
      m_wndSplit2.GetColumnInfo(1, spinfo.m_nCur, spinfo.m_nMin);
      float fpc4 = (float)spinfo.m_nCur / g_rctOld.Width();
      m_wndSplit2.GetColumnInfo(2, spinfo.m_nCur, spinfo.m_nMin);
      float fpc5 = (float)spinfo.m_nCur / g_rctOld.Width();
      m_wndSplit3.GetRowInfo(0, spinfo.m_nCur, spinfo.m_nMin);
      float fpc6 = (float)spinfo.m_nCur / g_rctOld.Height();
      m_wndSplit3.GetRowInfo(1, spinfo.m_nCur, spinfo.m_nMin);
      float fpc7 = (float)spinfo.m_nCur / g_rctOld.Height();

      m_wndSplit1.SetRowInfo(0, rctParent.Height() * fpc1, 100);
      m_wndSplit1.SetRowInfo(1, rctParent.Height() * fpc2, 25);

      int nMin1 = (m_nCurrentStyle == 0) ? 10 : 25;
      int nMin2 = (nMin1 == 10) ? 25 : 10;

      m_wndSplit2.SetColumnInfo(0, rctParent.Width() * fpc3, nMin1);
      m_wndSplit2.SetColumnInfo(1, rctParent.Width() * fpc4, 100);
      m_wndSplit2.SetColumnInfo(2, rctParent.Width() * fpc5, nMin2);

      m_wndSplit3.SetRowInfo(0, rctParent.Height() * fpc6, 50);
      m_wndSplit3.SetRowInfo(1, rctParent.Height() * fpc7, 50);

      m_wndSplit1.RecalcLayout();
      m_wndSplit2.RecalcLayout();
      m_wndSplit3.RecalcLayout();
    }
  }
}

void CMainFrame::ToggleCamera() { m_bCamPreview = !m_bCamPreview; }
void CMainFrame::OnFileClose() {}
void CMainFrame::OnFileExit()
{
  PostMessage(WM_CLOSE, 0, 0L);
}

// 0x00414ca0
void CMainFrame::OnFileLoadproject()
{
  if (!ConfirmAllModified())
    return;
  ProjectDialog();
}

// 0x00414ce0
void CMainFrame::OnFileNew()
{
  if (!ConfirmAllModified())
    return;
  Map_New();
}

// 0x00414d20
void CMainFrame::OnFileOpen()
{
  if (!ConfirmAllModified())
    return;
  OpenDialog();
}

void CMainFrame::OnPointfileOpen()
{
  if (Pointfile_HasPoints())
    Pointfile_Clear();
  else
    Pointfile_Check();
}
void CMainFrame::OnFilePrint() {}
void CMainFrame::OnFilePrintPreview() {}
// 0x00414da0
void CMainFrame::OnFileSave()
{
  if (!strcmp(currentmap, "unnamed.map"))
    SaveAsDialog(false);
  else
    Map_SaveFile(currentmap, 0);
}

// 0x00414de0
void CMainFrame::OnFileSaveAs() { SaveAsDialog(false); }

void CMainFrame::OnPerforceOpenForEdit() { P4_OpenForEdit((int *)currentmap); }
void CMainFrame::OnPerforceSubmit() { P4_Submit((int *)currentmap); }
void CMainFrame::OnPerforceAdd() { P4_AddFile((int *)currentmap); }
void CMainFrame::OnPerforceSync() { P4_Sync((int *)currentmap); }
void CMainFrame::OnViewXy100()
{
  if (m_pXYWnd)
    m_pXYWnd->SetScale(1.0f);
  g_nUpdateBits |= 6;
}
void CMainFrame::OnViewCenter()
{
  m_pCamWnd->Camera().angles[2] = m_pCamWnd->Camera().angles[0] = 0;
  m_pCamWnd->Camera().angles[1] = 22.5 * floor((m_pCamWnd->Camera().angles[1] + 11.0f) / 22.5);


  g_nUpdateBits |= 5;
}
// 0x00414ea0
void CMainFrame::OnSelectNext() { SelectNext(); g_nUpdateBits |= 5; }

// 0x00414eb0
void CMainFrame::OnSelectPrev() { SelectPrev(); g_nUpdateBits |= 5; }

// 0x00414ec0: show or hide the console pane (inspector mode 0x40)
void CMainFrame::OnViewConsole()
{
  int style = this->m_nCurrentStyle;
  if (style > 0 && style < 3)
  {
    if (style == 1)
    {
      if (::IsWindowVisible(g_qeglobals.d_hwndEntity) && inspector_mode == 0x40)
      {
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
        return;
      }
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x40);
    }
    else
    {
      if (inspector_mode == 0x40)
      {
        if (::IsWindowVisible(g_qeglobals.d_hwndEntity))
          ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
        else
          ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
        return;
      }
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x40);
    }
  }
}

// 0x00415100
void CMainFrame::OnViewDownfloor() { this->m_pCamWnd->Cam_ChangeFloor(0); }

void CMainFrame::OnLinkKeepSelection()
{
  g_PrefsDlg.m_bLinkSelect = !g_PrefsDlg.m_bLinkSelect;
  g_PrefsDlg.SavePrefs();
}
// 0x00415140
void CMainFrame::OnViewEntity()
{
  if (this->m_nCurrentStyle == 0 || this->m_nCurrentStyle == 1 || this->m_nCurrentStyle == 3)
  {
    if (::IsWindowVisible(g_qeglobals.d_hwndEntity) && inspector_mode == 0x80)
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
    else
    {
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x80);
    }
  }
  else
  {
    if (inspector_mode == 0x80)
    {
      if (::IsWindowVisible(g_qeglobals.d_hwndEntity))
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
      else
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
    }
    else
    {
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x80);
    }
  }
}

// 0x004151e0
void CMainFrame::OnViewYz()
{
  if (this->m_nCurrentStyle != 2)
  {
    this->m_pXYWnd->SetViewType(0);
    this->m_pXYWnd->PositionView();
  }
  g_nUpdateBits |= 2;
}

// 0x00415210: File menu MRU item (ids 0x1f40..0x1f49)
void CMainFrame::OnMru(UINT nID)
{
  DoMru(GetSafeHwnd(), (WORD)nID);
}

void CMainFrame::OnEditLayerCycle() { Texture_SetActiveLayer((radMat_t *)((g_qeglobals.activeMaterial + 1) % 2)); }

void CMainFrame::OnRenderMethodMaterial() { Texture_SetActiveLayer((radMat_t *)0); }

void CMainFrame::OnRenderMethodLightmap() { Texture_SetActiveLayer((radMat_t *)1); }

void CMainFrame::OnTextureFilterNearest() { Dvar_SetStringByName("r_textureMode", "nearest"); g_nUpdateBits |= 1; }
void CMainFrame::OnTextureFilterLinear() { Dvar_SetStringByName("r_textureMode", "linear"); g_nUpdateBits |= 1; }
void CMainFrame::OnTextureFilterBilinear() { Dvar_SetStringByName("r_textureMode", "bilinear"); g_nUpdateBits |= 1; }
void CMainFrame::OnTextureFilterTrilinear() { Dvar_SetStringByName("r_textureMode", "trilinear"); g_nUpdateBits |= 1; }
void CMainFrame::OnTextureFilterAnisotropic() { Dvar_SetStringByName("r_textureMode", "anisotropic"); g_nUpdateBits |= 1; }
void CMainFrame::OnTextureRenderMode(UINT nID) { Texture_SetMode(nID); }
void CMainFrame::OnFilterUsage(UINT nID) { Texture_SetUsageFilter(nID - 60000); }
void CMainFrame::OnFilterLocale(UINT nID) { Texture_SetLocaleFilter(nID - 60256); }
void CMainFrame::OnFilterSurfaceType(UINT nID) { Texture_SetSurfaceTypeFilter(nID - 60512); }
// 0x00415390: show or hide the texture pane (inspector mode 0x10)
void CMainFrame::OnViewTextureMode()
{
  int style = this->m_nCurrentStyle;
  if (style > 0 && style < 3)
  {
    if (style == 1)
    {
      if (::IsWindowVisible(g_qeglobals.d_hwndEntity) && inspector_mode == 0x10)
      {
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
        return;
      }
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x10);
    }
    else
    {
      if (inspector_mode == 0x10)
      {
        if (::IsWindowVisible(g_qeglobals.d_hwndEntity))
          ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
        else
          ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOW);
        return;
      }
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOW);
      SetInspectorMode(0x10);
    }
  }
}

// 0x00415650
void CMainFrame::OnViewUpfloor() { this->m_pCamWnd->Cam_ChangeFloor(1); }

// 0x00415660
void CMainFrame::OnViewXy()
{
  if (this->m_nCurrentStyle != 2)
  {
    this->m_pXYWnd->SetViewType(2);
    this->m_pXYWnd->PositionView();
  }
  g_nUpdateBits |= 2;
}

void CMainFrame::OnViewZ100() {}

// 0x004156a0
void CMainFrame::OnViewZoomin()
{
  if (m_pXYWnd && m_pXYWnd->Active())
  {
    m_pXYWnd->SetScale(m_pXYWnd->Scale() * 1.25f);
    if (m_pXYWnd->Scale() > 160.0f)
      m_pXYWnd->SetScale(160.0f);
    g_activeXYScale = m_pXYWnd->Scale();
  }
  z.scale *= 1.25f;
  g_nUpdateBits |= 6;
  if (z.scale > 160.0f)
    z.scale = 160.0f;
  g_nUpdateBits |= 0x28;
}

// 0x00415750
void CMainFrame::OnViewZoomout()
{
  float scale;
  CXYWnd *xy = this->m_pXYWnd;
  if (xy && xy->m_bActive)
  {
    scale = xy->m_fScale;
    scale *= 0.8f;
    if (scale < 0.003125f)
      scale = 0.003125f;
    xy->m_fScale = scale;
    g_activeXYScale = scale;
    if (scale != 0.0f)
      goto done;
  }
  scale = z.scale * 0.8f;
  if (scale < 0.003125f)
    scale = 0.003125f;
done:
  z.scale = scale;
  g_nUpdateBits |= 0x2e;
}

#include "../src/universal/com_math.h"

// 0x004157f0: move the camera along its view direction by a wheel step
void CMainFrame::CameraWheelMove(float step)
{
  float angles[3];

  if (::GetKeyState(VK_SHIFT) & 0x8000)
    step = (g_PrefsDlg.m_nMoveSpeed * 0.7f) * step * 0.1f;
  else if (::GetKeyState(VK_MENU) & 0x8000)
    step = (g_PrefsDlg.m_nMoveSpeed * 0.7f) * step * 1.6f;
  else
    step = (g_PrefsDlg.m_nMoveSpeed * 0.7f) * step * 0.4f;
  VectorCopy(m_pCamWnd->m_Camera.angles, angles);
  if (::GetKeyState(VK_CONTROL) & 0x8000)
    angles[0] = 0.0f;
  else
    angles[0] = -angles[0];
  AngleVectors(angles, angles, NULL, NULL);
  VectorMA(m_pCamWnd->m_Camera.origin, -step, angles, m_pCamWnd->m_Camera.origin);
  g_nUpdateBits |= 1;
}

void CMainFrame::OnViewZzoomin()
{
  z.scale *= 1.25f;
  if (z.scale > 160.0f)
    z.scale = 160.0f;
  g_nUpdateBits |= 0x28;
}
void CMainFrame::OnViewZzoomout()
{
  z.scale *= 0.8f;
  if (z.scale < 0.003125f)
    z.scale = 0.003125f;
  g_nUpdateBits |= 0x28;
}
// 0x004159e0
void CMainFrame::OnViewXz()
{
  if (this->m_nCurrentStyle != 2)
  {
    this->m_pXYWnd->SetViewType(1);
    this->m_pXYWnd->PositionView();
  }
  g_nUpdateBits |= 2;
}

// Q3Radiant OnGrid1: the grid size menu range 0x8116..0x811e
void CMainFrame::OnGridSize(UINT nID)
{
  HMENU hMenu = ::GetMenu(GetSafeHwnd());
  ::CheckMenuItem(hMenu, 0x8116, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x8117, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x8118, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x8119, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x811a, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x811b, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x811c, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x811d, MF_BYCOMMAND | MF_UNCHECKED);
  ::CheckMenuItem(hMenu, 0x811e, MF_BYCOMMAND | MF_UNCHECKED);
  int shift;
  switch (nID)
  {
  case 0x8116: shift = 0; break;
  case 0x8117: shift = 1; break;
  case 0x8118: shift = 2; break;
  case 0x8119: shift = 3; break;
  case 0x811a: shift = 4; break;
  case 0x811b: shift = 5; break;
  case 0x811c: shift = 6; break;
  case 0x811d: shift = 7; break;
  case 0x811e: shift = 8; break;
  default: shift = g_qeglobals.d_gridsize; break;
  }
  g_qeglobals.d_gridsize = 1 << shift;
  if (g_PrefsDlg.m_bSnapTToGrid)
    g_qeglobals.d_savedinfo.m_nTextureTweak = g_qeglobals.d_gridsize;
  SetGridStatus();
  ::CheckMenuItem(hMenu, nID, MF_BYCOMMAND | MF_CHECKED);
  g_nUpdateBits |= 0xa;
}

// 0x00415b50 (Q3Radiant OnTexturesShowinuse shape): wait cursor, refresh the texture list, redraw the texture window
void CMainFrame::OnTexturesShowinuse()
{
  Sys_BeginWait();
  Texture_ShowInuse();
  if (this->m_pTexWnd)
    this->m_pTexWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

void CMainFrame::OnTexturesInspector() { Surf_OpenInspector(); }
void CMainFrame::OnMiscBenchmark() {}
void CMainFrame::OnMiscFindbrush() { DoFind(); }
void CMainFrame::OnMiscGoToPosition() { DoGotoPosition(); }
void CMainFrame::OnMiscNextleakspot() { Pointfile_Next(); }
void CMainFrame::OnMiscPreviousleakspot() { Pointfile_Prev(); }
void CMainFrame::OnMiscPrintxy() { WXY_Print(); }
// 0x00415c20 (Q3Radiant OnMiscSelectentitycolor): pick the entity colour, light entities use the light slot
void CMainFrame::OnMiscSelectentitycolor()
{
  if (!edit_entity)
    return;
  bool bLight = false;
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
  {
    if (b->owner->def->eclass->nShowFlags & 1)
    {
      Sys_Printf("Light selected, normalizing _color value.\n");
      bLight = true;
      break;
    }
  }
  int index = 5;
  if (bLight)
    index = 6;
#define COLOR_ENTRY(i, j) g_qeglobals.d_savedinfo.colors[i][j]
  CString strColor = ValueForKey(edit_entity->epairs, "_color");
  if (strColor.GetLength() > 0)
  {
    float fR, fG, fB;
    if (sscanf(strColor, "%f %f %f", &fR, &fG, &fB) == 3)
    {
      COLOR_ENTRY(index, 0) = fR;
      COLOR_ENTRY(index, 1) = fG;
      COLOR_ENTRY(index, 2) = fB;
      COLOR_ENTRY(index, 3) = 1.0f;
    }
  }
  if (inspector_mode == 0x80 && DoColor(index))
  {
    char buffer[100];
    sprintf(buffer, "%f %f %f", COLOR_ENTRY(index, 0), COLOR_ENTRY(index, 1), COLOR_ENTRY(index, 2));
    ::SetWindowText(hwndEnt[EntValueField], buffer);
    ::SetWindowText(hwndEnt[EntKeyField], "_color");
    AddProp();
  }
  g_nUpdateBits = -1;
}

void CMainFrame::OnScriptGroup() { DoScriptGroup(); }
void CMainFrame::OnDeleteExportables() { Map_DeleteExportables(); }
void CMainFrame::OnTextureBackground() { DoColor(0); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsCameraBack() { DoColor(4); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsMajor() { DoColor(3); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsMinor() { DoColor(2); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsXyBackground() { DoColor(1); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnBrushArbitrarysided()
{
  Undo_Start("arbitrary sided");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  DoSides(false, false, false);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}


// 0x00415ef0 (319 B): flip selection on axis and rotate fixedsize entity angles by 180
void DoFlip(const char *name, int axis)
{
  Undo_Start((char *)name);

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_FlipAxis(axis);
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
  {
    entity_t *e = b->owner->def;
    if (!e->eclass->fixedsize)
      continue;
    float angles[3];
    if (HasKey(e, "angles", 0))
      sscanf(ValueForKey(e->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
    else
    {
      angles[0] = 0.0f;
      angles[1] = 0.0f;
      angles[2] = 0.0f;
    }
    angles[axis] = (float)((int)(angles[axis] * (65536.0f / 360.0f) + 32768.0f) & 0xffff) * (360.0f / 65536.0f);
    SetKeyValue(b->owner->def, "angles", va("%g %g %g", angles[0], angles[1], angles[2]));
    brushdef_t *bd = b->def;
    BrushDef_Build(bd, true, true);




  }
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416030
void CMainFrame::OnBrushFlipx() { DoFlip("flip X", 0); }

// 0x00416050
void CMainFrame::OnBrushFlipy() { DoFlip("flip Y", 1); }

// 0x00416070
void CMainFrame::OnBrushFlipz() { DoFlip("flip Z", 2); }

// rotate the selection about X (matrix: -90 degree turn)
void CMainFrame::OnBrushRotatex()
{
  float mid[3], matrix[3][3], s, c;
  Undo_Start("rotate X");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_GetMid(mid);
  SinCosDegrees(-90.0f, &s, &c);
  AxisClear(matrix);
  matrix[1][1] = c;
  matrix[1][2] = -s;
  matrix[2][1] = s;
  matrix[2][2] = c;
  Select_ApplyMatrix_SelectedBrushes(mid, matrix[0], 1, 0, -90.0f, false);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnBrushRotatey()
{
  float mid[3], matrix[3][3], s, c;
  Undo_Start("rotate Y");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_GetMid(mid);
  SinCosDegrees(-90.0f, &s, &c);
  AxisClear(matrix);
  matrix[0][0] = c;
  matrix[0][2] = s;
  matrix[2][0] = -s;
  matrix[2][2] = c;
  Select_ApplyMatrix_SelectedBrushes(mid, matrix[0], 1, 1, -90.0f, false);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnBrushRotatez()
{
  float mid[3], matrix[3][3], s, c;
  Undo_Start("rotate Z");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_GetMid(mid);
  SinCosDegrees(-90.0f, &s, &c);
  AxisClear(matrix);
  matrix[0][0] = c;
  matrix[0][1] = -s;
  matrix[1][0] = s;
  matrix[1][1] = c;
  Select_ApplyMatrix_SelectedBrushes(mid, matrix[0], 1, 2, -90.0f, false);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnRegionOff() { Map_RemoveRegion(); }
void CMainFrame::OnRegionSetbrush() { Map_RegionBrush(); }
void CMainFrame::OnRegionSetselection() { Map_RegionSelectedBrushes(); }
void CMainFrame::OnRegionSettallbrush() { Map_RegionTallBrush(); }
void CMainFrame::OnRegionSetxy() { Map_RegionXY(); }
// 0x004162c0
void CMainFrame::OnSelectionArbitraryrotation()
{
  Undo_Start("arbitrary rotation");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  CRotateDlg dlg;
  dlg.DoModal();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnSelectionClone()
{
  Clone_Selection();
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    Brush_UpdateSpecialMaterialFlag(b->def);
  for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    Brush_UpdateSpecialMaterialFlag(b->def);
}

void CMainFrame::OnSplay() { Patch_SplayPoints(); }
void CMainFrame::OnLinkSelected() { LinkSelectedEntities(); }
// 0x004164a0
void CMainFrame::OnSelectionConnect()
{
  if (g_qeglobals.d_select_mode == 4)
    ConnectVertices();
  else if (!Patch_WeldSelected())
    ConnectEntities();
}

void CMainFrame::OnSetViewToEntity() { SetViewToEntity(); }
void CMainFrame::OnSelectConnected() { Select_Connected(); }

void CMainFrame::OnSelectionMakehollow()
{
  int count = 0;
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
  {
    if (++count > 1)
    {
      Sys_Printf("Can't hollow more than 1 brush at a time.\n");
      return;
    }
  }
  Undo_Start("hollow");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  CSG_MakeHollow();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416540
void CMainFrame::OnSelectionCsgmerge()
{
  Undo_Start("CSG merge");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  CSG_Merge();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416570
void CMainFrame::OnSelectionAutoCaulk()
{
  Undo_Start("Auto caulk");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_AutoCaulk();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnSelectionNoOutline() { g_qeglobals.dontDrawSelectedOutlines ^= 1; g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnSelectionNoTint() { g_qeglobals.dontDrawSelectedTint ^= 1; g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnSelectionDelete()
{
  Undo_Start("delete");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    Undo_AddEntity(b->owner->def);
  Select_Delete();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnSelectionDeselect()
{
  if (surfDlgGlob.hwnd)
  {
    ::PostMessage(surfDlgGlob.hwnd, WM_COMMAND, IDCANCEL, 0);
    return;
  }
  if (g_bClipMode)
  {
    OnViewClipper();
    return;
  }
  if (g_bRotateMode)
  {
    OnSelectMouserotate();
    return;
  }
  if (g_bScaleMode)
  {
    OnSelectMousescale();
    return;
  }
  if (g_qeglobals.d_select_mode == 4 && g_qeglobals.d_num_move_points > 0)
  {
    g_qeglobals.d_num_move_points = 0;
    g_nUpdateBits = -1;
    return;
  }
  Select_Deselect(true);
  this->m_strStatus[2] = " ";
  this->UpdateStatusText();
}

void CMainFrame::OnSelectionDragEdges()
{
  if (g_qeglobals.d_select_mode == 2)
  {
    g_qeglobals.d_select_mode = 0;
    g_qeglobals.selectObject = 0;
    g_nUpdateBits = -1;
    return;
  }
  SetupVertexSelection();
  if (g_qeglobals.d_numpoints)
  {
    int previous = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 2;
    if (previous == 11)
    {
      CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
      g_nUpdateBits = -1;
      return;
    }
    if (previous == 10)
      SoftSelect_EndPaint();
  }
  g_nUpdateBits = -1;
}

void CMainFrame::OnSelectionDragVertices()
{
  int previous = g_qeglobals.d_select_mode;
  if (previous != 1 && previous != 4)
  {
    if (OnlyPatchesSelected())
    {
      Patch_EditPatch();
      g_nUpdateBits = -1;
      return;
    }
    if (AnyPatchesSelected())
    {
      Terrain_Edit();
      g_nUpdateBits = -1;
      return;
    }
    if (!AnyPatchesSelected())
    {
      SetupVertexSelection();
      if (g_qeglobals.d_numpoints)
      {
        previous = g_qeglobals.d_select_mode;
        g_qeglobals.d_select_mode = 1;
        if (previous == 11)
        {
          CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
          g_nUpdateBits = -1;
          return;
        }
        if (previous == 10)
          SoftSelect_EndPaint();
      }
    }
  }
  else
  {
    g_qeglobals.d_select_mode = 0;
    if (previous == 11)
      CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (previous == 10)
      SoftSelect_EndPaint();
    g_qeglobals.selectObject = 0;
  }
  g_nUpdateBits = -1;
}

void CMainFrame::OnOrientToFloor()
{
  g_PrefsDlg.m_bOrientModel ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x81ab, MAKELONG(g_PrefsDlg.m_bOrientModel != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}

// 0x004168c0: drops the selected brushes to the floor, with random turns and scale for models
void CMainFrame::OnDropSelected()
{
  CString str;
  vec3_t dir, start, end, delta;

  Undo_Start("drop selection");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  g_PrefsDlg.LoadPrefs();
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
  {
    Select_ResetMode();

    if (b->owner->def->eclass->fixedsize && g_PrefsDlg.m_bDropModel)
    {
      SetKeyValue(b->owner->def, "angles", "0 0 0");
      Brush_RotateAxis(b, 0, randomf() * 5.0f - 2.5f, true, false);
      Brush_RotateAxis(b, 1, randomf() * 5.0f - 2.5f, true, false);
      Brush_RotateAxis(b, 2, randomf() * 360.0f, true, false);
      float base = g_PrefsDlg.m_nScaleBase / 100.0f;
      float range = g_PrefsDlg.m_nScaleRange / 100.0f;
      str.Format("%f", randomf() * (range + range) + base - range);
      SetKeyValue(b->owner->def, "modelscale", str);
    }

    VectorSet(dir, 0, 0, -1);
    VectorCopy(b->owner->def->origin, start);
    if (b->owner->def->eclass->fixedsize)
      start[2] += 16.0f;
    edTrace_t trace = Trace_AllDirectionsIfFailed(start, dir, 0x200);
    if (!trace.brush)
      continue;
    if (b->owner->def->eclass->fixedsize && g_PrefsDlg.m_bOrientModel)
      AlignEntityToFace_OrientToFloor(b->owner->def, trace.normal);
    VectorMA(start, trace.dist, dir, end);
    if (!g_PrefsDlg.m_bForceZeroDropHeight)
      end[2] += g_PrefsDlg.m_nDropHeight;
    if (!b->owner->def->eclass->fixedsize && !g_PrefsDlg.m_bNoClamp)
    {
      for (int i = 0; i < 3; i++)
        end[i] = floor(end[i] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
    }
    VectorSubtract(end, b->owner->def->origin, delta);
    Brush_Move(b->def, delta, false);
  }
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416e90
void CMainFrame::OnSelectionMakeDetail()
{
  Undo_Start("make detail");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_ChangeBrushType(0x2080, 0x8000000);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416ed0
void CMainFrame::OnSelectionMakeStructural()
{
  Undo_Start("make structural");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_ChangeBrushType(0x8002084, 0);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416f10
void CMainFrame::OnSelectionMakeWeaponclip()
{
  Undo_Start("make weaponclip");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_ChangeBrushType(0, 0x8002080);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416f50
void CMainFrame::OnSelectionMakeNonColliding()
{
  Undo_Start("make noncolliding");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_ChangeBrushType(0, 0x8000004);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416f90
void CMainFrame::OnSelectionMakeSplitCoplanar()
{
  Undo_Start("make split coplanar geo");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_ChangeBrushToolflags(0, 0x100);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00416fd0
void CMainFrame::OnSelectionMakeDontSplitCoplanar()
{
  Undo_Start("make don't split coplanar geo");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Select_ChangeBrushToolflags(0x100, 0);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnSelectionCompleteTall() { Select_CompleteTall(); }
void CMainFrame::OnSelectionInside() { Select_Inside(); }
void CMainFrame::OnSelectionPartialTall() { Select_PartialTall(); }
void CMainFrame::OnSelectionTouching() { Select_Touching(); }
void CMainFrame::OnSelectionUngroupentity() { Select_Ungroup(); }
// 0x00417060
void CMainFrame::OnSelectionTargetname() { Select_ByTargetname(); }

// 0x00417070
void CMainFrame::OnSelectionClassname() { Select_ByClassname(); }
void CMainFrame::OnSelectionKeyValue() { Select_ByKeyValueDialog(); }
void CMainFrame::OnMiscMayaExport() { DoMayaExport(); }
// 0x004170b0
void CMainFrame::OnPopupRenderMethod() { HandlePopup(this, 124); }

// 0x004170c0
void CMainFrame::OnSplines() { HandlePopup(this, 170); }

// 0x004170e0
void CMainFrame::OnPopupSelection() { HandlePopup(this, 125); }

// 0x004170f0
void CMainFrame::OnViewChange()
{
  if (this->m_nCurrentStyle != 2)
  {
    CXYWnd *xy = this->m_pXYWnd;
    if (xy->m_nViewType == 2)
      xy->SetViewType(1);
    else if (xy->m_nViewType == 1)
      xy->SetViewType(0);
    else
      xy->SetViewType(2);
    this->m_pXYWnd->PositionView();
    g_nUpdateBits |= 2;
  }
}

void CMainFrame::OnViewCameraupdate() { g_nUpdateBits |= 1; }
void CMainFrame::OnUpdateViewCameraupdate(CCmdUI *pCmdUI)
{
  pCmdUI->Enable(!m_bCamPreview);
}
void CMainFrame::OnSizing(UINT nSide, LPRECT pRect)
{
  CFrameWnd::OnSizing(nSide, pRect);
  ::GetClientRect(m_hWnd, &g_rctOld);
}

void CMainFrame::OnHelpAbout() { DoAbout(); }
// 0x004171b0
void CMainFrame::OnViewClipper()
{
  if (this->m_pActiveXY)
  {
    if (g_bClipMode)
    {
      this->m_pActiveXY->SetClipMode(false);
      ::SendMessage(this->m_wndToolBar.m_hWnd, 0x402, 0x800f, 0);
      return;
    }
    if (g_bRotateMode)
      OnSelectMouserotate();
    this->m_pActiveXY->SetClipMode(true);
    ::SendMessage(this->m_wndToolBar.m_hWnd, 0x402, 0x800f, 1);
  }
}

void CMainFrame::OnCameraAngleDown()
{
  m_pCamWnd->Camera().angles[0] -= 22.5;
  if (m_pCamWnd->Camera().angles[0] < -85.0f)
    m_pCamWnd->Camera().angles[0] = -85.0f;
  g_nUpdateBits |= 1;
}
void CMainFrame::OnCameraAngleUp()
{
  m_pCamWnd->Camera().angles[0] += 22.5;
  if (m_pCamWnd->Camera().angles[0] > 85.0f)
    m_pCamWnd->Camera().angles[0] = 85.0f;
  g_nUpdateBits |= 1;
}
void CMainFrame::OnCameraBack()
{
  if (!Patch_ShiftSelection(0, 1, false))
  {
    CCamWnd *cam = m_pCamWnd;
    cam->Camera().origin[0] -= cam->Camera().forward[0] * 32.0f;
    cam->Camera().origin[1] -= cam->Camera().forward[1] * 32.0f;
    cam->Camera().origin[2] -= cam->Camera().forward[2] * 32.0f;
    g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
  }
}

void CMainFrame::OnCameraDown()
{
  CCamWnd *cam = m_pCamWnd;
  cam->Camera().origin[2] -= 32.0f;
  g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
}
void CMainFrame::OnCameraForward()
{
  if (!Patch_ShiftSelection(0, -1, false))
  {
    CCamWnd *cam = m_pCamWnd;
    cam->Camera().origin[0] += cam->Camera().forward[0] * 32.0f;
    cam->Camera().origin[1] += cam->Camera().forward[1] * 32.0f;
    cam->Camera().origin[2] += cam->Camera().forward[2] * 32.0f;
    g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
  }
}

// 0x00417400
void CMainFrame::OnCameraLeft()
{
  if (!Patch_ShiftSelection(1, 0, false))
  {
    m_pCamWnd->m_Camera.angles[1] += 22.5;
    g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
  }
}

// 0x00417450
void CMainFrame::OnCameraRight()
{
  if (!Patch_ShiftSelection(-1, 0, false))
  {
    m_pCamWnd->m_Camera.angles[1] -= 22.5;
    g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
  }
}

void CMainFrame::OnCameraStrafeleft()
{
  CCamWnd *cam = m_pCamWnd;
  cam->Camera().origin[0] -= cam->Camera().right[0] * 32.0f;
  cam->Camera().origin[1] -= cam->Camera().right[1] * 32.0f;
  cam->Camera().origin[2] -= cam->Camera().right[2] * 32.0f;
  g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
}
void CMainFrame::OnCameraStraferight()
{
  CCamWnd *cam = m_pCamWnd;
  cam->Camera().origin[0] += cam->Camera().right[0] * 32.0f;
  cam->Camera().origin[1] += cam->Camera().right[1] * 32.0f;
  cam->Camera().origin[2] += cam->Camera().right[2] * 32.0f;
  g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
}
// 0x00417580
void CMainFrame::OnVertexSelectUp() { Patch_ShiftSelection(0, -1, true); }

// 0x004175a0
void CMainFrame::OnVertexSelectDown() { Patch_ShiftSelection(0, 1, true); }

// 0x004175c0
void CMainFrame::OnVertexSelectRight() { Patch_ShiftSelection(1, 0, true); }

// 0x004175e0
void CMainFrame::OnVertexSelectLeft() { Patch_ShiftSelection(-1, 0, true); }

void CMainFrame::OnCameraUp()
{
  CCamWnd *cam = m_pCamWnd;
  cam->Camera().origin[2] += 32.0f;
  g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 3 : 1;
}
void CMainFrame::OnGridToggle() { g_qeglobals.d_showgrid = !g_qeglobals.d_showgrid; g_nUpdateBits |= 0xa; }
void CMainFrame::OnPrefs()
{
  int nView = g_PrefsDlg.m_nView;
  int nTextureBar = g_PrefsDlg.m_bTextureBar;
  g_PrefsDlg.LoadPrefs();
  if (g_PrefsDlg.DoModal() == IDOK)
  {
    if (g_PrefsDlg.m_nView != nView)
      this->MessageBox("You need to restart CoD2Radiant for the view changes to take place.", NULL, 0);
    if (this->m_pTexWnd)
      this->m_pTexWnd->UpdatePrefs();
    if (nTextureBar != g_PrefsDlg.m_bTextureBar)
    {
      if (nTextureBar)
        this->ShowControlBar(&this->m_wndTextureBar, TRUE, TRUE);
      else
        this->ShowControlBar(&this->m_wndTextureBar, FALSE, TRUE);
      this->m_wndTextureBar.Invalidate();
    }
    CMenu *pMenu = this->GetMenu();
    if (pMenu)
      pMenu->CheckMenuItem(0x8019, MF_BYCOMMAND | (g_PrefsDlg.m_bNoClamp ? 0 : MF_CHECKED));
    Patch_RebuildAll();
    g_nUpdateBits = -1;
  }
}

// show or hide one child window
void CMainFrame::OnTogglecamera()
{
  if (m_nCurrentStyle > 0 && m_nCurrentStyle < 3 && m_pCamWnd && m_pCamWnd->GetSafeHwnd())
  {
    if (::IsWindowVisible(m_pCamWnd->GetSafeHwnd()))
      m_pCamWnd->ShowWindow(SW_HIDE);
    else
      m_pCamWnd->ShowWindow(SW_SHOW);
  }
}
void CMainFrame::OnToggleconsole()
{
  if (m_nCurrentStyle > 0 && m_nCurrentStyle < 3 && m_pEditWnd && m_pEditWnd->GetSafeHwnd())
  {
    if (::IsWindowVisible(m_pEditWnd->GetSafeHwnd()))
      m_pEditWnd->ShowWindow(SW_HIDE);
    else
      m_pEditWnd->ShowWindow(SW_SHOW);
  }
}
void CMainFrame::OnToggleview()
{
  if (m_nCurrentStyle == 1 && m_pXYWnd && m_pXYWnd->GetSafeHwnd())
  {
    if (::IsWindowVisible(m_pXYWnd->GetSafeHwnd()))
      m_pXYWnd->ShowWindow(SW_HIDE);
    else
      m_pXYWnd->ShowWindow(SW_SHOW);
  }
}

// 0x00417840
void CMainFrame::OnTogglez()
{
  if (this->m_nCurrentStyle == 1 || this->m_nCurrentStyle == 2)
  {
    if (this->m_pZWnd && this->m_pZWnd->GetSafeHwnd())
    {
      if (::IsWindowVisible(this->m_pZWnd->GetSafeHwnd()))
        this->m_pZWnd->ShowWindow(SW_HIDE);
      else
        this->m_pZWnd->ShowWindow(SW_SHOW);
    }
  }
  else
    Undo_Redo();
}

void CMainFrame::OnToggleLockMoves()
{
  g_PrefsDlg.m_bTextureLock = !g_PrefsDlg.m_bTextureLock;
  CMenu *pMenu = GetMenu();
  if (pMenu)
    pMenu->CheckMenuItem(0x8011, MF_BYCOMMAND | (g_PrefsDlg.m_bTextureLock ? MF_CHECKED : MF_UNCHECKED));
  g_PrefsDlg.SavePrefs();
  SetGridStatus();
}

void CMainFrame::OnToggleLockLightmap()
{
  g_PrefsDlg.m_bLightmapLock = !g_PrefsDlg.m_bLightmapLock;
  CMenu *pMenu = GetMenu();
  if (pMenu)
    pMenu->CheckMenuItem(0x81d5, MF_BYCOMMAND | (g_PrefsDlg.m_bLightmapLock ? MF_CHECKED : MF_UNCHECKED));
  g_PrefsDlg.SavePrefs();
  SetGridStatus();
}

// 0x00417970
void CMainFrame::OnEditMapinfo()
{
  CMapInfo dlg;
  dlg.DoModal();
}

// 0x004179e0 (not written)

// 0x00417a30
void CMainFrame::OnEditEntityinfo()
{
  CEntityListDlg dlg;
  dlg.DoModal();
}

// 0x00417a90
void CMainFrame::OnViewNextview()
{
  if (this->m_nCurrentStyle != 2)
  {
    CXYWnd *xy = this->m_pXYWnd;
    if (xy->m_nViewType == 2)
      xy->SetViewType(1);
    else if (xy->m_nViewType == 1)
      xy->SetViewType(0);
    else
      xy->SetViewType(2);
    this->m_pXYWnd->PositionView();
    g_nUpdateBits |= 2;
  }
}

// 0x00417ae0
void CMainFrame::OnHelpCommandlist()
{
  CCommandsDlg dlg;
  dlg.DoModal();
}

// 0x00417b50 (Q3Radiant OnFileNewproject, reduced to the project-name flow)
void CMainFrame::OnFileNewproject()
{
  CNewProjDlg dlg;
  if (dlg.DoModal() != IDOK)
    return;
  if (dlg.m_strName.IsEmpty())
    return;
  char buf[0x400];
  strcpy(buf, dlg.m_strName);
  Com_StripExtension(buf, buf);
  strcat(buf, ".prj");
  g_strProject = buf;
  DoProjectSettings();
}

// 0x00417cf0 (63 B), this in ebx
void CMainFrame::UpdateStatusText()
{
  for (int i = 0; i < 6; i++)
  {
    if (m_strStatus[i].GetLength() >= 0 && m_wndStatusBar.GetSafeHwnd())
      m_wndStatusBar.SetPaneText(i, m_strStatus[i], TRUE);
  }
}
// Q3Radiant SetStatusText
void CMainFrame::SetStatusText(int nPane, const char *pText)
{
  if (pText && nPane <= 5 && nPane > 0)
  {
    m_strStatus[nPane] = pText;
    UpdateStatusText();
  }
}


void CMainFrame::UpdateWindows(int nBits)
{
  if (!g_bScreenUpdates)
    return;
  if (nBits & 6)
    if (m_pXYWnd)
      m_pXYWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
  if ((nBits & 1) || ((nBits & 0x100) && m_bCamPreview))
    if (m_pCamWnd)
      m_pCamWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
  if (nBits & 0x28)
    if (m_pZWnd)
      m_pZWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
  if (nBits & 0x10)
    if (m_pTexWnd)
      m_pTexWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
}

extern "C" void Sys_UpdateWindows(unsigned v) { g_nUpdateBits |= v; }
void CMainFrame::OnFlipClip()
{
  if (m_pActiveXY)
  {
    g_bSwitch = !g_bSwitch;
    g_nUpdateBits |= 0x102;
  }
}
// 0x00417e40
void CMainFrame::OnClipSelected()
{
  if (this->m_pActiveXY && g_bClipMode)
  {
    Undo_Start("clip selected");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    this->m_pActiveXY->Clip();
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
    return;
  }
  if (g_bPatchBendMode)
    Patch_BendHandleEnter();
}

// 0x00417ea0
void CMainFrame::OnSplitSelected()
{
  if (this->m_pActiveXY)
  {
    Undo_Start("split selected");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    this->m_pActiveXY->SplitClip();
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
  }
}

// 0x00417ef0
CXYWnd *CMainFrame::ActiveXY() { return m_pActiveXY; }

void CMainFrame::OnToggleviewXz() {}
void CMainFrame::OnToggleviewYz() {}
void CMainFrame::OnColorsBrush() { DoColor(9); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsClipper() { DoColor(12); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsWireframe() { DoColor(23); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsGridText() { DoColor(8); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsSelectedbrush() { DoColor(10); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsSelectedbrushCamera() { DoColor(11); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsGridblock() { DoColor(7); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsViewname() { DoColor(13); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsDetailBrush() { DoColor(14); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsToggleDrawSurfs() { DoColor(15); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsWeaponclip() { DoColor(19); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColors22() { DoColor(22); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsSelfaceCamera() { DoColor(16); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsFuncGroup() { DoColor(17); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsFuncCullGroup() { DoColor(18); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsSizeInfo() { DoColor(20); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnColorsModel() { DoColor(21); g_nUpdateBits |= 0xffffffff; }
void CMainFrame::OnThemeQ4()
{
  g_qeglobals.d_savedinfo.colors[0][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[2][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[2][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[2][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[3][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][1] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[4][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[12][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[12][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[13][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[13][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[13][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[13][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[14][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[14][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][0] = 0.1f;
  g_qeglobals.d_savedinfo.colors[15][1] = 0.4f;
  g_qeglobals.d_savedinfo.colors[15][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[17][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[18][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[19][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[19][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[19][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[19][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[20][0] = 0.65f;
  g_qeglobals.d_savedinfo.colors[20][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[21][0] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[21][2] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[22][0] = 0.8f;
  g_qeglobals.d_savedinfo.colors[22][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[22][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[22][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[23][0] = 0.2f;
  g_qeglobals.d_savedinfo.colors[23][1] = 0.17f;
  g_qeglobals.d_savedinfo.colors[23][2] = 0.14f;
  g_qeglobals.d_savedinfo.colors[23][3] = 1.0f;
  g_nUpdateBits = -1;
}

void CMainFrame::OnThemeQ3()
{
  g_qeglobals.d_savedinfo.colors[0][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[3][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][1] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[4][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[12][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[12][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[13][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[13][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[13][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[13][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[14][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[14][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][0] = 0.4f;
  g_qeglobals.d_savedinfo.colors[15][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[15][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[17][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[18][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[19][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[19][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[19][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[19][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[22][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[20][0] = 0.65f;
  g_qeglobals.d_savedinfo.colors[20][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[21][0] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[21][2] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[22][0] = 0.8f;
  g_qeglobals.d_savedinfo.colors[22][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[22][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[23][0] = 0.2f;
  g_qeglobals.d_savedinfo.colors[23][1] = 0.17f;
  g_qeglobals.d_savedinfo.colors[23][2] = 0.14f;
  g_qeglobals.d_savedinfo.colors[23][3] = 1.0f;
  g_nUpdateBits = -1;
}

void CMainFrame::OnThemeBlackGreen()
{
  g_qeglobals.d_savedinfo.colors[0][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[1][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[1][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[1][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[2][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[2][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[2][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[3][0] = 0.3f;
  g_qeglobals.d_savedinfo.colors[3][1] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[4][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[12][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[12][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[13][0] = 0.7f;
  g_qeglobals.d_savedinfo.colors[13][1] = 0.7f;
  g_qeglobals.d_savedinfo.colors[13][2] = 0.7f;
  g_qeglobals.d_savedinfo.colors[13][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[14][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[14][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][0] = 0.4f;
  g_qeglobals.d_savedinfo.colors[15][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[15][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[17][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[18][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[19][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[19][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[19][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[19][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[20][0] = 0.65f;
  g_qeglobals.d_savedinfo.colors[20][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[21][0] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[21][2] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[22][0] = 0.8f;
  g_qeglobals.d_savedinfo.colors[22][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[22][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[22][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[23][0] = 0.2f;
  g_qeglobals.d_savedinfo.colors[23][1] = 0.17f;
  g_qeglobals.d_savedinfo.colors[23][2] = 0.14f;
  g_qeglobals.d_savedinfo.colors[23][3] = 1.0f;
  g_nUpdateBits = -1;
}

void CMainFrame::OnThemeInverted()
{
  g_qeglobals.d_savedinfo.colors[0][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[0][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[1][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[1][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[1][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[2][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[2][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[2][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[3][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[3][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[3][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[4][0] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[4][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][0] = 0.2f;
  g_qeglobals.d_savedinfo.colors[8][1] = 0.7f;
  g_qeglobals.d_savedinfo.colors[8][2] = 0.55f;
  g_qeglobals.d_savedinfo.colors[8][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[10][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[11][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[12][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[12][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[9][1] = 0.5f;
  g_qeglobals.d_savedinfo.colors[9][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[9][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[13][0] = 0.7f;
  g_qeglobals.d_savedinfo.colors[13][1] = 0.7f;
  g_qeglobals.d_savedinfo.colors[13][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[13][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[14][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][1] = 0.8f;
  g_qeglobals.d_savedinfo.colors[14][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[14][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][0] = 0.4f;
  g_qeglobals.d_savedinfo.colors[15][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[15][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][0] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][1] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][2] = 0.25f;
  g_qeglobals.d_savedinfo.colors[16][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[17][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[18][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[18][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[19][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[19][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[19][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[19][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[20][0] = 0.65f;
  g_qeglobals.d_savedinfo.colors[20][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[21][0] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[21][2] = 0.85f;
  g_qeglobals.d_savedinfo.colors[21][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[22][0] = 0.8f;
  g_qeglobals.d_savedinfo.colors[22][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[22][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[22][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[23][0] = 0.2f;
  g_qeglobals.d_savedinfo.colors[23][1] = 0.17f;
  g_qeglobals.d_savedinfo.colors[23][2] = 0.14f;
  g_qeglobals.d_savedinfo.colors[23][3] = 1.0f;
  g_nUpdateBits = -1;
}

void CMainFrame::OnThemePreston()
{
  g_qeglobals.d_savedinfo.colors[0][0] = 0.63f;
  g_qeglobals.d_savedinfo.colors[0][1] = 0.63f;
  g_qeglobals.d_savedinfo.colors[0][2] = 0.63f;
  g_qeglobals.d_savedinfo.colors[0][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[1][0] = 0.63f;
  g_qeglobals.d_savedinfo.colors[1][1] = 0.63f;
  g_qeglobals.d_savedinfo.colors[1][2] = 0.63f;
  g_qeglobals.d_savedinfo.colors[1][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[2][0] = 0.57f;
  g_qeglobals.d_savedinfo.colors[2][1] = 0.57f;
  g_qeglobals.d_savedinfo.colors[2][2] = 0.57f;
  g_qeglobals.d_savedinfo.colors[2][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[3][0] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][1] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[3][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[4][0] = 0.63f;
  g_qeglobals.d_savedinfo.colors[4][1] = 0.63f;
  g_qeglobals.d_savedinfo.colors[4][2] = 0.63f;
  g_qeglobals.d_savedinfo.colors[4][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[7][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[7][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[8][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[8][1] = 0.27f;
  g_qeglobals.d_savedinfo.colors[8][2] = 0.1f;
  g_qeglobals.d_savedinfo.colors[8][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][0] = 0.26f;
  g_qeglobals.d_savedinfo.colors[10][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[10][2] = 0.64f;
  g_qeglobals.d_savedinfo.colors[10][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][0] = 0.26f;
  g_qeglobals.d_savedinfo.colors[11][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[11][2] = 0.64f;
  g_qeglobals.d_savedinfo.colors[11][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[12][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][1] = 0.0f;
  g_qeglobals.d_savedinfo.colors[12][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[12][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[9][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[9][1] = 0.02f;
  g_qeglobals.d_savedinfo.colors[9][2] = 0.38f;
  g_qeglobals.d_savedinfo.colors[9][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[13][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[13][1] = 0.27f;
  g_qeglobals.d_savedinfo.colors[13][2] = 0.1f;
  g_qeglobals.d_savedinfo.colors[13][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[14][0] = 0.66f;
  g_qeglobals.d_savedinfo.colors[14][1] = 0.67f;
  g_qeglobals.d_savedinfo.colors[14][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[14][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][0] = 0.1f;
  g_qeglobals.d_savedinfo.colors[15][1] = 0.4f;
  g_qeglobals.d_savedinfo.colors[15][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[15][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][0] = 0.26f;
  g_qeglobals.d_savedinfo.colors[16][1] = 1.0f;
  g_qeglobals.d_savedinfo.colors[16][2] = 0.64f;
  g_qeglobals.d_savedinfo.colors[16][3] = 0.25f;
  g_qeglobals.d_savedinfo.colors[17][0] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][1] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][2] = 0.75f;
  g_qeglobals.d_savedinfo.colors[17][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[18][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[18][1] = 0.5f;
  g_qeglobals.d_savedinfo.colors[18][2] = 0.5f;
  g_qeglobals.d_savedinfo.colors[18][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[19][0] = 0.79f;
  g_qeglobals.d_savedinfo.colors[19][1] = 0.8f;
  g_qeglobals.d_savedinfo.colors[19][2] = 0.1f;
  g_qeglobals.d_savedinfo.colors[19][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[20][0] = 0.0f;
  g_qeglobals.d_savedinfo.colors[20][1] = 0.27f;
  g_qeglobals.d_savedinfo.colors[20][2] = 0.1f;
  g_qeglobals.d_savedinfo.colors[20][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[21][0] = 0.88f;
  g_qeglobals.d_savedinfo.colors[21][1] = 0.89f;
  g_qeglobals.d_savedinfo.colors[21][2] = 1.0f;
  g_qeglobals.d_savedinfo.colors[21][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[22][0] = 0.8f;
  g_qeglobals.d_savedinfo.colors[22][1] = 0.6f;
  g_qeglobals.d_savedinfo.colors[22][2] = 0.0f;
  g_qeglobals.d_savedinfo.colors[22][3] = 1.0f;
  g_qeglobals.d_savedinfo.colors[23][0] = 0.2f;
  g_qeglobals.d_savedinfo.colors[23][1] = 0.17f;
  g_qeglobals.d_savedinfo.colors[23][2] = 0.14f;
  g_qeglobals.d_savedinfo.colors[23][3] = 1.0f;
  g_nUpdateBits = -1;
}

void CMainFrame::OnSnaptogrid()
{
  CPrefsDlg *prefs = &g_PrefsDlg;
  prefs->m_bNoClamp ^= 1;
  prefs->SavePrefs();
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8019, MAKELONG(g_PrefsDlg.m_bNoClamp == 0, 0));
}
// 0x00418d40 (Q3Radiant OnSelectionScale)
void CMainFrame::OnSelectScale()
{
  CScaleDialog dlg;
  if (dlg.DoModal() == IDOK)
  {
    if (dlg.m_fX < 0 || dlg.m_fY < 0 && dlg.m_fZ < 0)
    {
      Sys_Printf("Cannot scale by a negative value.");
      return;
    }
    if ((dlg.m_fX == 0 || dlg.m_fY == 0 || dlg.m_fZ == 0) && !OnlyPatchesSelected())
    {
      Sys_Printf("Can only scale patches by zero.");
      return;
    }
    Undo_Start("scale");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    Select_Scale(dlg.m_fX, dlg.m_fY, dlg.m_fZ);
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
    g_nUpdateBits = -1;
    return;
  }
}

// 0x00418ec0
void CMainFrame::OnSelectMouserotate()
{
  if (this->m_pActiveXY)
  {
    if (g_bClipMode)
      OnViewClipper();
    if (g_bRotateMode)
    {
      CXYWnd *xy = this->m_pActiveXY;
      xy->SetRotateMode(false);
      this->m_wndToolBar.SendMessage(0x402, 0x802a, 0);
      for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
      {
        if (b->patch == 0)
        {
          Map_BuildBrushData();
          return;
        }
      }
    }
    else
    {
      CXYWnd *xy = this->m_pActiveXY;
      if (xy->SetRotateMode(true))
      {
        this->m_wndToolBar.SendMessage(0x402, 0x802a, 1);
        return;
      }
      this->m_wndToolBar.SendMessage(0x402, 0x802a, 0);
    }
  }
}

// 0x00418f90
extern "C" void __fastcall LeaveRotateMode(CMainFrame *self)
{
  CWnd *window = self->m_pActiveXY;
  if (window)
  {
    g_bRotateMode = false;
    ::RedrawWindow(window->m_hWnd, NULL, NULL, 0x105);
    ::SendMessage(self->m_wndToolBar.m_hWnd, 0x402, 0x802a, 0);
  }
}

extern "C" void LeaveRotateModeGlobal()
{
  CWnd *window = g_pParentWnd->m_pActiveXY;
  if (window)
  {
    g_bRotateMode = false;
    ::RedrawWindow(window->m_hWnd, NULL, NULL, 0x105);
  }
}
// 0x00419000
void CMainFrame::OnEditCopybrush()
{
  if (this->m_pActiveXY)
    this->m_pActiveXY->Copy();
}

void CMainFrame::OnEditPastebrush()
{
  if (this->m_pActiveXY)
    this->m_pActiveXY->Paste();
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    Brush_UpdateSpecialMaterialFlag(b->def);
  for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    Brush_UpdateSpecialMaterialFlag(b->def);
}

void CMainFrame::OnEditUndo() { Undo_Undo(); }
void CMainFrame::OnEditRedo() { Undo_Redo(); }
// 0x004190a0
void CMainFrame::OnUpdateEditUndo(CCmdUI *pCmdUI)
{
  pCmdUI->Enable((unsigned char)Undo_UndoAvailable());
}

void CMainFrame::OnUpdateEditRedo(CCmdUI *pCmdUI)
{
  bool enable = g_lastredo != 0;
  pCmdUI->Enable(enable);
}
// 0x00419100
void CMainFrame::OnSelectionTextureSnapDec()
{
  if (--g_qeglobals.d_savedinfo.m_nTextureTweak == 0)
    g_qeglobals.d_savedinfo.m_nTextureTweak = -1;
  SetGridStatus();
}

// 0x00419120
void CMainFrame::OnTextureFit() { Brush_FitTexture(1.0f, 1.0f, 0); g_nUpdateBits = -1; }

// 0x00419140
void CMainFrame::OnTextureFitAll() { Brush_FitTexture(1.0f, 1.0f, 1); g_nUpdateBits = -1; }

// 0x00419160
void CMainFrame::OnSelectionTextureSnapInc()
{
  if (++g_qeglobals.d_savedinfo.m_nTextureTweak == 0)
    g_qeglobals.d_savedinfo.m_nTextureTweak = 1;
  SetGridStatus();
}

// 0x00419180
void CMainFrame::OnTexRotateClockwise() { Brush_RotateTexture(GridSizeToRotateStep()); }

// 0x00419190
void CMainFrame::OnTexRotateCounterCW() { Brush_RotateTexture(-GridSizeToRotateStep()); }

// 0x004191a0
void CMainFrame::OnTexShiftUp() { Brush_ShiftTexture(0, (float)(g_qeglobals.d_gridsize * 2)); }

// 0x004191d0
void CMainFrame::OnTexShiftDown() { Brush_ShiftTexture(0, (float)(-g_qeglobals.d_gridsize * 2)); }

// 0x00419200
void CMainFrame::OnTexShiftLeft() { Brush_ShiftTexture((float)(g_qeglobals.d_gridsize * 2), 0); }

// 0x00419230
void CMainFrame::OnTexShiftRight() { Brush_ShiftTexture((float)(-g_qeglobals.d_gridsize * 2), 0); }

// the grid menu item that matches the current grid size gets the check mark
#define CHECK_GRID_ITEM(hMenu) \
  int id; \
  switch (g_qeglobals.d_gridsize) \
  { \
  case 1: id = 0x8116; break; \
  case 2: id = 0x8117; break; \
  case 4: id = 0x8118; break; \
  case 8: id = 0x8119; break; \
  case 0x10: id = 0x811a; break; \
  case 0x20: id = 0x811b; break; \
  case 0x40: id = 0x811c; break; \
  case 0x100: id = 0x811d; break; \
  case 0x200: id = 0x811e; break; \
  default: return; \
  } \
  ::CheckMenuItem(hMenu, id, MF_BYCOMMAND | MF_CHECKED);

#define UNCHECK_GRID_ITEMS(hMenu) \
  ::CheckMenuItem(hMenu, 0x8116, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x8117, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x8118, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x8119, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x811a, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x811b, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x811c, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x811d, MF_BYCOMMAND | MF_UNCHECKED); \
  ::CheckMenuItem(hMenu, 0x811e, MF_BYCOMMAND | MF_UNCHECKED)

// 0x00419260: grid size up (the carve also holds 0x004193e0 and both switch tables)
void CMainFrame::OnGridNext()
{
  if (g_qeglobals.d_gridsize < 64)
  {
    g_qeglobals.d_gridsize <<= 1;
    g_nUpdateBits |= 0xa;
    SetGridStatus();
    HMENU hMenu = ::GetMenu(GetSafeHwnd());
    UNCHECK_GRID_ITEMS(hMenu);
    CHECK_GRID_ITEM(hMenu)
  }
}

// 0x004193e0: grid size down
void CMainFrame::OnGridPrev()
{
  if (g_qeglobals.d_gridsize > 1)
  {
    g_qeglobals.d_gridsize >>= 1;
    g_nUpdateBits |= 0xa;
    SetGridStatus();
    HMENU hMenu = ::GetMenu(GetSafeHwnd());
    UNCHECK_GRID_ITEMS(hMenu);
    CHECK_GRID_ITEM(hMenu)
  }
}

// grid, texture, rotate and cubic-clip state in status pane 4
void CMainFrame::SetGridStatus()
{
  CString strStatus;
  char c1 = g_PrefsDlg.m_bTextureLock ? 'M' : ' ';
  char c2 = g_PrefsDlg.m_bRotateLock ? 'R' : ' ';
  char c3 = g_PrefsDlg.m_bLightmapLock ? 'L' : ' ';
  strStatus.Format("G:%i T:%i R:%i C:%i L:%c%c", g_qeglobals.d_gridsize, g_qeglobals.d_savedinfo.m_nTextureTweak, GridSizeToRotateStep(), g_PrefsDlg.m_nCubicScale, c1, c2, c3);
  SetStatusText(4, strStatus);
}

// 0x00419660
extern "C" void __fastcall RefreshGridStatus(CMainFrame *self) { self->SetGridStatus(); }

void CMainFrame::OnTextureReplaceall() { CFindTextureDlg::show(); }
#include "refexport.h"
void CMainFrame::OnTextureRefresh() { re.R_ReloadImages(); g_nUpdateBits |= 0xffffffff; }
// 0x004196a0
void CMainFrame::OnScalelockX()
{
  if ((g_nScaleHow & 2) && (g_nScaleHow & 4))
  {
    g_nScaleHow = 0;
    this->m_wndToolBar.SendMessage(0x402, 0x802e, 0);
    this->m_wndToolBar.SendMessage(0x402, 0x802f, 0);
    this->m_wndToolBar.SendMessage(0x402, 0x8030, 0);
  }
  else
  {
    g_nScaleHow = 6;
    this->m_wndToolBar.SendMessage(0x402, 0x802e, 1);
    this->m_wndToolBar.SendMessage(0x402, 0x802f, 0);
    this->m_wndToolBar.SendMessage(0x402, 0x8030, 0);
  }
}

void CMainFrame::OnScalelockY()
{
  if ((g_nScaleHow & 1) && (g_nScaleHow & 4))
  {
    g_nScaleHow = 0;
    this->m_wndToolBar.SendMessage(0x402, 0x802e, 0);
    this->m_wndToolBar.SendMessage(0x402, 0x802f, 0);
    this->m_wndToolBar.SendMessage(0x402, 0x8030, 0);
  }
  else
  {
    g_nScaleHow = 5;
    this->m_wndToolBar.SendMessage(0x402, 0x802e, 0);
    this->m_wndToolBar.SendMessage(0x402, 0x802f, 1);
    this->m_wndToolBar.SendMessage(0x402, 0x8030, 0);
  }
}

void CMainFrame::OnScalelockZ()
{
  if ((g_nScaleHow & 1) && (g_nScaleHow & 2))
  {
    g_nScaleHow = 0;
    ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x802e, 0);
    ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x802f, 0);
    ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8030, 0);
  }
  else
  {
    g_nScaleHow = 3;
    ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x802e, 0);
    ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x802f, 0);
    ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8030, 1);
  }
}

void CMainFrame::OnSelectMousescale()
{
  if (this->m_pActiveXY)
  {
    if (g_bClipMode)
      OnViewClipper();
    if (g_bRotateMode)
    {
      g_bRotateMode = false;
      this->m_pActiveXY->RedrawWindow(NULL, NULL, 0x105);
      this->m_wndToolBar.SendMessage(0x402, 0x802d, 0);
    }
    if (g_bScaleMode)
    {
      g_bScaleMode = false;
      this->m_pActiveXY->RedrawWindow(NULL, NULL, 0x105);
      this->m_wndToolBar.SendMessage(0x402, 0x802d, 0);
    }
    else
    {
      g_bScaleMode = true;
      this->m_pActiveXY->RedrawWindow(NULL, NULL, 0x105);
      this->m_wndToolBar.SendMessage(0x402, 0x802d, 1);
    }
  }
}

void CMainFrame::OnFileProjectsettings() { DoProjectSettings(); }
void CMainFrame::OnAssociateEntities() { DoScriptGroup(); }
void CMainFrame::OnDisassociateEntities() { Select_ClearScriptGroup(); }
void CMainFrame::OnSelectedAssociated() { SelectedAssociated(); }
void CMainFrame::OnLightShiftUp() { Select_ScaleLights(1.1f); g_nUpdateBits = -1; }
void CMainFrame::OnLightShiftDown() { Select_ScaleLights(0.9f); g_nUpdateBits = -1; }
void CMainFrame::OnCylinderHeightUp() { Light_Height(1.1f); g_nUpdateBits = -1; }
void CMainFrame::OnCylinderHeightDown() { Light_Height(0.9f); g_nUpdateBits = -1; }
// 0x00419a10
void CMainFrame::OnOverBrightShiftUp() { OverbrightShift(-0.05f); Patch_Subdivide(-1); g_nUpdateBits = -1; }

// 0x00419a30
void CMainFrame::OnOverBrightShiftDown() { OverbrightShift(0.05f); Patch_Subdivide(1); g_nUpdateBits = -1; }

// 0x00419a60
void CMainFrame::OnViewCubein()
{
  CPrefsDlg *prefs = &g_PrefsDlg;
  if (--prefs->m_nCubicScale < 1)
    prefs->m_nCubicScale = 1;
  prefs->SavePrefs();
  g_nUpdateBits |= 1;
  this->SetGridStatus();
}

// 0x00419ab0
void CMainFrame::OnViewCubeout()
{
  CPrefsDlg *prefs = &g_PrefsDlg;
  if (++prefs->m_nCubicScale > 220)
    prefs->m_nCubicScale = 220;
  prefs->SavePrefs();
  g_nUpdateBits |= 1;
  this->SetGridStatus();
}

void CMainFrame::OnViewCubicclipping()
{
  g_PrefsDlg.m_bCubicClipping ^= 1;
  CMenu *pMenu = GetMenu();
  if (pMenu)
    pMenu->CheckMenuItem(0x8031, MF_BYCOMMAND | (g_PrefsDlg.m_bCubicClipping ? MF_CHECKED : MF_UNCHECKED));
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8031, MAKELONG(g_PrefsDlg.m_bCubicClipping != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 1;
}

// 0x00419b90
void CMainFrame::OnFileSaveregion() { SaveAsDialog(true); }

void CMainFrame::OnUpdateFileSaveregion(CCmdUI *pCmdUI)
{
  pCmdUI->Enable(region_active);
}
// 0x00419bc0
void CMainFrame::OnSelectionMovedown()
{
  Undo_Start("move up");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  float vec[3];
  vec[0] = vec[1] = 0;
  vec[2] = (float)-g_qeglobals.d_gridsize;
  Select_Move(vec, 1);
  g_nUpdateBits |= 0xb;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00419c30
void CMainFrame::OnSelectionMoveup()
{
  float vec[3];
  vec[2] = (float)g_qeglobals.d_gridsize;
  vec[0] = vec[1] = 0;
  Select_Move(vec, 1);
  g_nUpdateBits |= 0xb;
}

void CMainFrame::OnToolbarMain() {}
void CMainFrame::OnToolbarTexture() {}
// 0x00419c90
void CMainFrame::OnSelectionPrint()
{
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    Brush_Print(b->def);
}

// 0x00419cc0
void CMainFrame::UpdateTextureBar()
{
  if (m_wndTextureBar.GetSafeHwnd())
    m_wndTextureBar.GetSurfaceAttributes();
}

// 0x00419ce0
void CMainFrame::OnBrushMakecone()
{
  Undo_Start("make cone");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  DoSides(true, false, false);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x00419d40
void CMainFrame::OnToggleLockRotations()
{
  g_PrefsDlg.m_bRotateLock ^= 1;
  CMenu *pMenu = this->GetMenu();
  if (pMenu)
    ::CheckMenuItem(pMenu->m_hMenu, 0x8043, g_PrefsDlg.m_bRotateLock ? MF_CHECKED : MF_UNCHECKED);
  g_PrefsDlg.SavePrefs();
  this->SetGridStatus();
}

void CMainFrame::OnFileImportmap()
{
  CFileDialog dlgFile(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "Map files (*.map)|*.map||", this);
  if (dlgFile.DoModal() == IDOK)
    Map_ImportFile(dlgFile.GetPathName().GetBuffer(0));
}

void CMainFrame::OnFileExportmap()
{
  CFileDialog dlgFile(FALSE, "map", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "Map files (*.map)|*.map||", this);
  if (dlgFile.DoModal() == IDOK)
    Map_SaveSelected(dlgFile.GetPathName().GetBuffer(0));
}

void CMainFrame::OnDistanceBetweenEntities() { Get_DistanceBetweenEnts(); }
void CMainFrame::OnTurnTerrainEdges() { Terrain_TurnLongEdges(); }
// 0x00419fa0
void CMainFrame::OnSelectionSelectNudgedown() { NudgeSelection(3, g_qeglobals.d_gridsize); }

// 0x00419fc0
void CMainFrame::OnSelectionSelectNudgeleft() { NudgeSelection(0, g_qeglobals.d_gridsize); }

// 0x00419fd0
void CMainFrame::OnSelectionSelectNudgeright() { NudgeSelection(2, g_qeglobals.d_gridsize); }

// 0x00419ff0
void CMainFrame::OnSelectionSelectNudgeup() { NudgeSelection(1, g_qeglobals.d_gridsize); }


// 0x0041a010 (652 B): NudgeSelection
void CMainFrame::NudgeSelection(int nDirection, int nAmount)
{
  if (g_bRotateMode)
  {
    int nAxis = 0;
    if (ActiveXY()->GetViewType() == 2)
    {
      nAxis = 2;
    }
    else if (g_pParentWnd->ActiveXY()->GetViewType() == 1)
    {
      nAxis = 1;
      nAmount = -nAmount;
    }

    if (nDirection == 2 || nDirection == 3)
    {
      nAmount = -nAmount;
    }

    float fDeg = (float)-nAmount;
    float fAdj = (float)nAmount;

    g_vRotation[nAxis] += fAdj;
    CString strStatus;
    strStatus.Format("Rotation x:: %.1f  y:: %.1f  z:: %.1f", g_vRotation[0], g_vRotation[1], g_vRotation[2]);
    g_pParentWnd->SetStatusText(2, strStatus);
    Select_RotateAxis(nAxis, fDeg, false, true);
    g_nUpdateBits = -1;
  }
  else if (g_bScaleMode)
  {
    if (nDirection == 0 || nDirection == 3)
    {
      nAmount = -nAmount;
    }
    float v[3];
    v[0] = v[1] = v[2] = 1.0f;
    if (nAmount > 0)
    {
      v[0] = 1.1f;
      v[1] = 1.1f;
      v[2] = 1.1f;
    }
    else
    {
      v[0] = 0.9f;
      v[1] = 0.9f;
      v[2] = 0.9f;
    }

    Select_Scale((g_nScaleHow & 1) ? v[0] : 1.0,
                 (g_nScaleHow & 2) ? v[1] : 1.0,
                 (g_nScaleHow & 4) ? v[2] : 1.0);
    g_nUpdateBits = -1;
  }
  else
  {
    int nDim;
    if (nDirection == 0)
    {
      nDim = m_pActiveXY->m_nViewType == 0 ? 1 : 0;
      nAmount = -nAmount;
    }
    else if (nDirection == 1)
    {
      nDim = m_pActiveXY->m_nViewType == 2 ? 1 : 2;
    }
    else if (nDirection == 2)
    {
      nDim = m_pActiveXY->m_nViewType == 0 ? 1 : 0;
    }
    else
    {
      nDim = m_pActiveXY->m_nViewType == 2 ? 1 : 2;
      nAmount = -nAmount;
    }
    float vec[3];
    vec[0] = vec[1] = vec[2] = 0;
    vec[nDim] = (float)nAmount;
    Select_Move(vec, 1);
    g_nUpdateBits = -1;
  }
}

BOOL CMainFrame::PreTranslateMessage(MSG *pMsg)
{
  return CFrameWnd::PreTranslateMessage(pMsg);
}

// 0x0041a2b0
void CMainFrame::Nudge(int axis, float amount)
{
  float vec[3];
  vec[0] = vec[1] = vec[2] = 0;
  vec[axis] = amount;
  Select_Move(vec, 1);
  g_nUpdateBits = -1;
}

void CMainFrame::OnDontselectcurve()
{
  g_PrefsDlg.m_bSelectCurves ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8054, MAKELONG(g_PrefsDlg.m_bSelectCurves == 0, 0));
  g_PrefsDlg.SavePrefs();
}
// opens an extra camera window
void CMainFrame::OnDynamicLighting()
{
  CCamWnd *pCamWnd = new CCamWnd();
  CRect rect(100, 100, 300, 300);
  pCamWnd->Create("QCamera", "", WS_OVERLAPPEDWINDOW, rect, CWnd::GetDesktopWindow(), 12345);
  pCamWnd->ShowWindow(SW_SHOW);
}

// 0x0041a3e0
void CMainFrame::OnCurveSimplepatchmesh()
{
  Undo_Start("make simpe patch mesh");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  CPatchDensityDlg dlg;
  dlg.DoModal();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041a4d0
void CMainFrame::OnCurveSimpleterrainpatch()
{
  Undo_Start("make simple terrain mesh");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  CTerrainDensityDlg dlg;
  dlg.DoModal();
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnToggleCameraMovementMode()
{
  if (++g_PrefsDlg.m_bCameraMode > 2)
    g_PrefsDlg.m_bCameraMode = 0;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x80a8, MAKELONG(g_PrefsDlg.m_bCameraMode != 0, 0));
  g_PrefsDlg.SavePrefs();
}
void CMainFrame::OnToggleTextureAlphaRendering()
{
  g_PrefsDlg.m_bCameraMasked ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8172, MAKELONG(g_PrefsDlg.m_bCameraMasked != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 1;
}
void CMainFrame::OnDisableSelectionOfEntities()
{
  g_PrefsDlg.m_bEntitiesOff ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8176, MAKELONG(g_PrefsDlg.m_bEntitiesOff != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 1;
}
void CMainFrame::OnDisableSelectionOfSky()
{
  g_PrefsDlg.m_bSkyBrushOff ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8191, MAKELONG(g_PrefsDlg.m_bSkyBrushOff != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 1;
}
void CMainFrame::OnForceZeroDropHeight()
{
  g_PrefsDlg.m_bForceZeroDropHeight ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x81b6, MAKELONG(g_PrefsDlg.m_bForceZeroDropHeight != 0, 0));
  g_PrefsDlg.SavePrefs();
}
void CMainFrame::OnToggleDrawSurfs()
{
  g_PrefsDlg.m_bDrawToggle ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8178, MAKELONG(g_PrefsDlg.m_bDrawToggle != 0, 0));
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    Brush_UpdateSpecialMaterialFlag(b->def);
  for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    Brush_UpdateSpecialMaterialFlag(b->def);
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

void CMainFrame::OnPlantModel()
{
  g_PrefsDlg.m_bDropModel ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8187, MAKELONG(g_PrefsDlg.m_bDropModel != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
void CMainFrame::OnTolerantWeld()
{
  g_PrefsDlg.m_bTolerantWeld ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8183, MAKELONG(g_PrefsDlg.m_bTolerantWeld != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
void CMainFrame::OnVertSnapModel()
{
  g_PrefsDlg.m_bVertSnapModel ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x81b7, MAKELONG(g_PrefsDlg.m_bVertSnapModel != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
void CMainFrame::OnVertSnapBrush()
{
  g_PrefsDlg.m_bVertSnapBrush ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x81b8, MAKELONG(g_PrefsDlg.m_bVertSnapBrush != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
void CMainFrame::OnVertSnapPrefab()
{
  g_PrefsDlg.m_bVertSnapPrefab ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x81b9, MAKELONG(g_PrefsDlg.m_bVertSnapPrefab != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}

void CMainFrame::OnRedistPatchPoints() { DoRedistPatchPts(); }
void CMainFrame::OnSelectableModels()
{
  g_PrefsDlg.m_bModelSelection ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8184, MAKELONG(g_PrefsDlg.m_bModelSelection != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
void CMainFrame::OnCenter2DOnCamera()
{
  CMainFrame *frame = g_pParentWnd;
  CXYWnd *dialog = frame->m_pActiveXY;
  float *src = frame->m_pCamWnd->m_Camera.origin;
  dialog->m_vOrigin[0] = src[0];
  dialog->m_vOrigin[1] = src[1];
  dialog->m_vOrigin[2] = src[2];
  g_nUpdateBits |= 2;
}
void CMainFrame::OnPatchWireframe()
{
  if (++g_PrefsDlg.m_bPatchWireframe > 2)
    g_PrefsDlg.m_bPatchWireframe = 0;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8059, MAKELONG(g_PrefsDlg.m_bPatchWireframe != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
// 0x0041aa80
void CMainFrame::OnCurvePatchcone()
{
  Undo_Start("make curve cone");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(1, 0, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041aad0
void CMainFrame::OnCurvePatchtube()
{
  Undo_Start("make curve cylinder");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 0, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnPatchWeld()
{
  g_PrefsDlg.m_bPatchWeld ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x805a, MAKELONG(g_PrefsDlg.m_bPatchWeld != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
// 0x0041ab70
void CMainFrame::OnCurvePatchbevel()
{
  Undo_Start("make bevel");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 1, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041abc0
void CMainFrame::OnCurvePatchendcap()
{
  Undo_Start("make end cap");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 0, 1, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnCurvePatchinvertedbevel() {}
void CMainFrame::OnCurvePatchinvertedendcap() {}
void CMainFrame::OnPatchDrilldown()
{
  g_PrefsDlg.m_bPatchDrillDown ^= 1;
  ::SendMessage(m_wndToolBar.m_hWnd, 0x402, 0x8061, MAKELONG(g_PrefsDlg.m_bPatchDrillDown != 0, 0));
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits |= 0xffffffff;
}
// 0x0041ac80
void CMainFrame::OnCurveInsertcolumnSingle()
{
  Undo_Start("insert colum");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 1, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041acd0
void CMainFrame::OnCurveInsertrowSingle()
{
  Undo_Start("insert row");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041ad20
void CMainFrame::OnCurveDeletecolumnSingle()
{
  Undo_Start("delete column");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(0, 1, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041ad70
void CMainFrame::OnCurveDeleterowSingle()
{
  Undo_Start("delete row");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(0, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041adc0
void CMainFrame::OnCurveInsertAddcolumn()
{
  Undo_Start("add (2) columns");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 1, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041ae10
void CMainFrame::OnCurveInsertAddrow()
{
  Undo_Start("add (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041ae60
void CMainFrame::OnCurveInsertcolumn()
{
  Undo_Start("insert (2) columns");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 1, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041aeb0
void CMainFrame::OnCurveInsertrow()
{
  Undo_Start("insert (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnCurveNegative() { Patch_ToggleInverted(); }
void CMainFrame::OnCurveNegativeTextureX() { Patch_InvertTexture(0); }
void CMainFrame::OnCurveNegativeTextureY() { Patch_InvertTexture(1); }
// 0x0041af30
void CMainFrame::OnCurveDeleteFirstcolumn()
{
  Undo_Start("delete first (2) columns");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(0, 1, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041af80
void CMainFrame::OnCurveDeleteFirstrow()
{
  Undo_Start("delete first (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(0, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041afd0
void CMainFrame::OnCurveDeleteLastcolumn()
{
  Undo_Start("delete last (2) columns");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(0, 1, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b020
void CMainFrame::OnCurveDeleteLastrow()
{
  Undo_Start("delete last (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(0, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b070
void CMainFrame::OnPatchBend()
{
  Patch_BendToggle();
  ::SendMessage(this->m_wndToolBar.m_hWnd, 0x402, 0x8072, MAKELONG(g_bPatchBendMode != 0, 0));
  g_nUpdateBits = -1;
}

// 0x0041b0b0
void CMainFrame::OnPatchRedisperse()
{
  Patch_InsDelToggle();
  ::SendMessage(this->m_wndToolBar.m_hWnd, 0x402, 0x8068, MAKELONG(g_bPatchInsertMode != 0, 0));
  g_nUpdateBits = -1;
}

void CMainFrame::OnPatchEnter() {}


// 0x0041b100: with a brush of a non-world entity selected, select the entity's next brush
void CMainFrame::OnPatchTab()
{
  if (g_bPatchBendMode)
  {
    Patch_BendHandleTAB();
    return;
  }
  if (g_bPatchInsertMode)
  {
    Patch_InsDelHandleTAB();
    return;
  }
  brush_t *selected = selected_brushes.next;
  if (selected != &selected_brushes)
  {
    entityInst_t *ent = selected->owner;
    if (stricmp(ent->def->eclass->name, "worldspawn"))
    {
      Select_Deselect(true);
      brush_t *next = ent->brushes.ownerNext;
      while (next != &ent->brushes)
      {
        if (selected == next)
        {
          next = next->ownerNext;
          break;
        }
        next = next->ownerNext;
      }
      if (next == &ent->brushes)
        next = next->ownerNext;
      Select_Brush(next, false, true, false);
      g_nUpdateBits = -1;
    }
  }
}

// Sync four toolbar buttons and their menu checks with the mode flags.
extern "C" void CMainFrame_UpdatePatchToolbarButtons(CMainFrame *self)
{
  ::SendMessage(self->m_wndToolBar.m_hWnd, 0x402, 0x8072, MAKELONG(g_bPatchBendMode != 0, 0));
  ::SendMessage(self->m_wndToolBar.m_hWnd, 0x402, 0x8068, MAKELONG(g_bPatchInsertMode != 0, 0));
  ::SendMessage(self->m_wndToolBar.m_hWnd, 0x402, 0x8174, MAKELONG(g_qeglobals.bLockPatchVerts != 0, 0));
  ::SendMessage(self->m_wndToolBar.m_hWnd, 0x402, 0x8173, MAKELONG(g_qeglobals.bUnlockPatchVerts != 0, 0));
  ::SendMessage(self->m_wndToolBar.m_hWnd, 0x402, 0x8175, MAKELONG(g_qeglobals.d_select_mode == 11, 0));
  ::CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), 0x8174, g_qeglobals.bLockPatchVerts ? MF_CHECKED : MF_UNCHECKED);
  ::CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), 0x8173, g_qeglobals.bUnlockPatchVerts ? MF_CHECKED : MF_UNCHECKED);
  ::CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), 0x8175, g_qeglobals.d_select_mode == 11 ? MF_CHECKED : MF_UNCHECKED);
}
void CMainFrame::OnCurvePatchdensetube()
{
  Undo_Start("dense cylinder");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 0, 0, 0);
  Undo_Start("add (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
  Undo_Start("insert (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnCurvePatchverydensetube()
{
  Undo_Start("very dense cylinder");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 0, 0, 0);
  Undo_Start("add (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
  Undo_Start("insert (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
  Undo_Start("add (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
  Undo_Start("insert (2) rows");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_AdjustSelected(1, 0, 0);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b470
void CMainFrame::OnCurveCap()
{
  Undo_Start("curve cap");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_CapCurrent();
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b4b0
void CMainFrame::OnCurveRedisperseCols() { Patch_DisperseColumns(); g_nUpdateBits = -1; }

// 0x0041b4c0
void CMainFrame::OnCurveRedisperseRows() { Patch_DisperseRows(); g_nUpdateBits = -1; }

// 0x0041b4d0
void CMainFrame::OnDropPatchVertices() { Patch_RedistributeVerts(); g_nUpdateBits = -1; }

// 0x0041b4e0
void CMainFrame::OnPatchNaturalize() { Patch_NaturalizeSelected(0, 0, g_qeglobals.d_texelScale, g_qeglobals.d_texelScale); g_nUpdateBits = -1; }

// 0x0041b500
void CMainFrame::OnPatchSnapToGrid()
{
  Undo_Start("snap to grid");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_SnapVertToGrid();
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b540
void CMainFrame::OnCurvePatchsquare()
{
  Undo_Start("square cylinder");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 0, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b590
void CMainFrame::CheckTextureScale(int id)
{
  CMenu *pMenu = this->GetMenu();
  if (pMenu)
  {
    ::CheckMenuItem(pMenu->m_hMenu, 0x8082, MF_UNCHECKED);
    ::CheckMenuItem(pMenu->m_hMenu, 0x8081, MF_UNCHECKED);
    ::CheckMenuItem(pMenu->m_hMenu, 0x8080, MF_UNCHECKED);
    ::CheckMenuItem(pMenu->m_hMenu, 0x807f, MF_UNCHECKED);
    ::CheckMenuItem(pMenu->m_hMenu, 0x807e, MF_UNCHECKED);
    ::CheckMenuItem(pMenu->m_hMenu, id, MF_CHECKED);
  }
  g_PrefsDlg.SavePrefs();
  Texture_ResetPosition();
  g_nUpdateBits |= 0x10;
}

// 0x0041b640
void CMainFrame::OnTexturesScale10() { g_PrefsDlg.m_nTextureScale = 10; CheckTextureScale(0x8082); }

// 0x0041b660
void CMainFrame::OnTexturesScale100() { g_PrefsDlg.m_nTextureScale = 100; CheckTextureScale(0x807f); }

// 0x0041b680
void CMainFrame::OnTexturesScale200() { g_PrefsDlg.m_nTextureScale = 200; CheckTextureScale(0x807e); }

// 0x0041b6a0
void CMainFrame::OnTexturesScale25() { g_PrefsDlg.m_nTextureScale = 25; CheckTextureScale(0x8081); }

// 0x0041b6c0
void CMainFrame::OnTexturesScale50() { g_PrefsDlg.m_nTextureScale = 50; CheckTextureScale(0x8080); }

void CMainFrame::OnAddTerrainRowColumn() { Patch_InsertRemoveFromVertPair(); }
// 0x0041b6f0
void CMainFrame::ExtrudeTerrainRow2() { ExtrudeTerrainRow(); }

void CMainFrame::OnRemoveTerrainRowColumn() { RemoveTerrainRowCol(); }
void CMainFrame::OnSplitPatch() { SplitPatch(); }
// 0x0041b720
void CMainFrame::OnCurveThicken()
{
  Undo_Start("curve thicken");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  CDialogThick dlg;
  if (dlg.DoModal() == IDOK)
  {
    Patch_Thicken(dlg.m_nAmount, dlg.m_bSeams != 0);
    g_nUpdateBits = -1;
  }
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041b7f0
void CMainFrame::OnCurveCyclecap() { Patch_NaturalizeSelected(1, 1, g_qeglobals.d_texelScale, g_qeglobals.d_texelScale); g_nUpdateBits = -1; }

// 0x0041b810
void CMainFrame::OnCurveMatrixTranspose() { Patch_Transpose(); g_nUpdateBits = -1; }

// 0x0041b820
void CMainFrame::SetEntityCheck()
{
  CMenu *pMenu = GetMenu();
  if (pMenu)
  {
    pMenu->CheckMenuItem(0x808d, MF_BYCOMMAND | (g_PrefsDlg.m_nEntityShowState == 0x1000 ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8094, MF_BYCOMMAND | (g_PrefsDlg.m_nEntityShowState == 0x10001 ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x808f, MF_BYCOMMAND | (g_PrefsDlg.m_nEntityShowState == 0x101 ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8090, MF_BYCOMMAND | (g_PrefsDlg.m_nEntityShowState == 0x110 ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8091, MF_BYCOMMAND | (g_PrefsDlg.m_nEntityShowState == 0x10010 ? MF_CHECKED : MF_UNCHECKED));
    pMenu->CheckMenuItem(0x8092, MF_BYCOMMAND | (g_PrefsDlg.m_nEntityShowState == 0x11010 ? MF_CHECKED : MF_UNCHECKED));
  }
}

// 0x0041b930
void CMainFrame::OnShowEntities() { HandlePopup(this, 160); }

// 0x0041b950
void CMainFrame::OnViewEntitiesasBoundingbox()
{
  g_PrefsDlg.m_nEntityShowState = 0x1000;
  SetEntityCheck();
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

// 0x0041b980
void CMainFrame::OnViewEntitiesasSelectedskinned()
{
  g_PrefsDlg.m_nEntityShowState = 0x110;
  SetEntityCheck();
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

// 0x0041b9b0
void CMainFrame::OnViewEntitiesasSelectedwireframe()
{
  g_PrefsDlg.m_nEntityShowState = 0x101;
  SetEntityCheck();
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

// 0x0041b9e0
void CMainFrame::OnViewEntitiesasSkinned()
{
  g_PrefsDlg.m_nEntityShowState = 0x10010;
  SetEntityCheck();
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

// 0x0041ba10
void CMainFrame::OnViewEntitiesasSkinnedandboxed()
{
  g_PrefsDlg.m_nEntityShowState = 0x11010;
  SetEntityCheck();
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

// 0x0041ba40
void CMainFrame::OnViewEntitiesasWireframe()
{
  g_PrefsDlg.m_nEntityShowState = 0x10001;
  SetEntityCheck();
  g_PrefsDlg.SavePrefs();
  g_nUpdateBits = -1;
}

void CMainFrame::OnTexturesShowall() { Texture_ShowAllAndUpdate(); }
void CMainFrame::OnPatchInspector() { DoPatchInspector(); }
// 0x0041ba90
void CMainFrame::OnSelectAllOfType()
{
  if (selected_brushes.next != &selected_brushes && selected_brushes.next->next == &selected_brushes)
    Select_AllOfType();
  else
    Select_ByTexture(0);
  g_nUpdateBits = -1;
}

// 0x0041bad0
void CMainFrame::OnSelectAllOfTypeRecursive()
{
  if (selected_brushes.next != &selected_brushes && selected_brushes.next->next == &selected_brushes)
    Select_AllOfType();
  else
    Select_ByTexture(1);
  g_nUpdateBits = -1;
}

void CMainFrame::ToggleLockPatchVertMode()
{
  g_qeglobals.bLockPatchVerts = !g_qeglobals.bLockPatchVerts;
  g_qeglobals.bUnlockPatchVerts = false;
  CMainFrame_UpdatePatchToolbarButtons(this);
}
void CMainFrame::ToggleUnlockPatchVertMode()
{
  g_qeglobals.bLockPatchVerts = false;
  g_qeglobals.bUnlockPatchVerts = !g_qeglobals.bUnlockPatchVerts;
  CMainFrame_UpdatePatchToolbarButtons(this);
}
void CMainFrame::OnCycleTerrainEdge()
{
  g_qeglobals.bLockPatchVerts = false;
  g_qeglobals.bUnlockPatchVerts = false;
  if (g_qeglobals.d_select_mode != 11)
  {
    int previous = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 11;
    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    if (previous == 10)
      SoftSelect_EndPaint();
  }
  else
  {
    g_qeglobals.d_select_mode = 0;
    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
  }
  CMainFrame_UpdatePatchToolbarButtons(this);
}
// 0x0041bbb0
void CMainFrame::OnCurveSquareEndcap()
{
  Undo_Start("square bevel");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 1, 0, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

// 0x0041bc00
void CMainFrame::OnCurveSquareBevel()
{
  Undo_Start("square endcap");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  Patch_BrushToMesh(0, 0, 1, 1);
  g_nUpdateBits = -1;
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnBrushPrimitivesSphere()
{
  Undo_Start("make sphere");

  Undo_AddBrushList((brush_t *)&selected_brushes);
  DoSides(false, true, false);
  Undo_TouchBrushList((brush_t *)&selected_brushes);
  Undo_End();
}

void CMainFrame::OnViewCrosshair() { g_bCrossHairs ^= 1; g_nUpdateBits |= 2; }
// 0x0041bcc0
void CMainFrame::OnHideSelected()
{
  for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    b->hiddenBrush = 1;
  g_nUpdateBits = -1;
  Select_Deselect(1);
}

void CMainFrame::OnHideUnselected()
{
  for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    b->hiddenBrush = 1;
  g_nUpdateBits = -1;
}
void CMainFrame::OnShowHidden() { Select_ShowAllHidden(); }
void CMainFrame::OnSelectionInvert() { Select_Invert(); g_nUpdateBits |= 0xb; }
// 0x0041bd40
extern "C" void __fastcall ToggleEntityInspector(CMainFrame *self)
{
  if (self->m_nCurrentStyle == 0 || self->m_nCurrentStyle == 3)
  {
    if (::IsWindowVisible(g_qeglobals.d_hwndEntity) && inspector_mode == 0x800)
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
    else
    {
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x800);
    }
  }
  else
  {
    if (inspector_mode == 0x800 && self->m_nCurrentStyle != 1)
    {
      if (::IsWindowVisible(g_qeglobals.d_hwndEntity))
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
      else
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
    }
    else
    {
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x800);
    }
  }
}

// 0x0041bde0
void CMainFrame::OnSplinesMode()
{
  int previous = g_qeglobals.d_select_mode;
  g_qeglobals.d_select_mode = 8;
  if (previous == 11)
    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
  else if (previous == 10)
    SoftSelect_EndPaint();
  g_qeglobals.selectObject = g_splineList->getPositionObj();
  g_splineList->clear();
  g_splineList->startEdit(true);
  showCameraInspector();
  g_nUpdateBits = -1;
}

// 0x0041be80
void CMainFrame::OnSplineLoad()
{
  g_splineList->load("maps/test.camera");
  g_splineList->buildCamera();
}
// 0x0041bea0
void CMainFrame::OnSplineSave() { g_splineList->save("maps/test.camera"); }

// 0x0041bec0
void CMainFrame::OnCameraInspector() { showCameraInspector(); g_nUpdateBits = -1; }

// 0x0041bed0
void CMainFrame::OnSplineTest()
{
  long start = GetTickCount();
  g_splineList->startCamera(start);
  float cycle = g_splineList->getTotalTime();
  long msecs = cycle * 1000;
  long current = start;
  vec3_t lookat;
  VectorClear(lookat);
  float dir[3] = {0};
  while (current < start + msecs)
  {
    float fov;
    g_splineList->getCameraInfo(current, g_pParentWnd->GetCamera()->Camera().origin, dir, &fov);
    g_pParentWnd->GetCamera()->Camera().angles[1] = atan2(dir[1], dir[0]) * 180 / 3.14159;
    g_pParentWnd->GetCamera()->Camera().angles[0] = asin(dir[2]) * 180 / 3.14159;
    g_pParentWnd->UpdateWindows(3);
    current = GetTickCount();
  }
  g_splineList->setRunning(false);
}
#line 4643
extern "C" void MainFrm_Stub2() {}
extern "C" void MainFrm_Stub3() {}
extern "C" void MainFrm_Stub4() {}

// Filter toggles: flip one exclude bit, sync the menu check, refresh the filter dialog (FilterSettings_UpdateChecks).
extern "C" void FilterSettings_UpdateChecks(CWnd *filterSettings);
#define FILTER_TOGGLE(name, field, mask, menuId, redraw) \
void CMainFrame::name() \
{ \
  g_qeglobals.field ^= mask; \
  if (g_qeglobals.field & mask) \
    CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), menuId, MF_UNCHECKED); \
  else \
    CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), menuId, MF_CHECKED); \
  FilterSettings_UpdateChecks(m_pFilterSettings); \
  g_nUpdateBits |= redraw; \
}

// 0x0041c0e0
void CMainFrame::OnCameraInterpolated()
{
  int previous = g_qeglobals.d_select_mode;
  g_qeglobals.d_select_mode = 8;
  if (previous == 11)
    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
  else if (previous == 10)
    SoftSelect_EndPaint();
  g_qeglobals.selectObject = g_splineList->startNewCamera(idCameraPosition::INTERPOLATED);
  showCameraInspector();
  g_nUpdateBits = -1;
}

// 0x0041c130
void CMainFrame::OnCameraSpline()
{
  int previous = g_qeglobals.d_select_mode;
  g_qeglobals.d_select_mode = 8;
  if (previous == 11)
    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
  else if (previous == 10)
    SoftSelect_EndPaint();
  g_qeglobals.selectObject = g_splineList->startNewCamera(idCameraPosition::SPLINE);
  showCameraInspector();
  g_nUpdateBits = -1;
}

// 0x0041c180
void CMainFrame::OnCameraFixed()
{
  int previous = g_qeglobals.d_select_mode;
  g_qeglobals.d_select_mode = 8;
  if (previous == 11)
    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
  else if (previous == 10)
    SoftSelect_EndPaint();
  g_qeglobals.selectObject = g_splineList->startNewCamera(idCameraPosition::FIXED);
  showCameraInspector();
  g_nUpdateBits = -1;
}

// 0x0041c1d0
void CMainFrame::OnFilterDlg()
{
  if (this->m_nCurrentStyle == 0 || this->m_nCurrentStyle == 1 || this->m_nCurrentStyle == 3)
  {
    if (::IsWindowVisible(g_qeglobals.d_hwndEntity) && inspector_mode == 0x2000)
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
    else
    {
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x2000);
    }
  }
  else
  {
    if (inspector_mode == 0x2000)
    {
      if (::IsWindowVisible(g_qeglobals.d_hwndEntity))
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
      else
        ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
    }
    else
    {
      ::ShowWindow(g_qeglobals.d_hwndEntity, SW_SHOWNORMAL);
      SetInspectorMode(0x2000);
    }
  }
}

// 0x0041c270: the wheel scrolls the texture pane, dollies the camera or zooms the XY view
BOOL CMainFrame::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
  BOOL overTex = FALSE;
  BOOL overCam = FALSE;
  CRect r;
  CPoint cur;

  if (zDelta == 0)
    return TRUE;
  if (m_pTexWnd)
  {
    if (g_PrefsDlg.m_nView != 1 || (inspector_mode == 0x10 && m_pTexWnd == CWnd::WindowFromPoint(pt)))
    {
      m_pTexWnd->GetClientRect(&r);
      m_pTexWnd->ClientToScreen(&r);
      ::GetCursorPos(&cur);
      if (cur.x >= r.left && cur.x <= r.right && cur.y >= r.top && cur.y <= r.bottom)
        overTex = TRUE;
    }
  }
  if (m_pCamWnd && g_PrefsDlg.m_bCameraUseWheel)
  {
    if (g_PrefsDlg.m_nView != 1 || m_pCamWnd == CWnd::WindowFromPoint(pt))
    {
      CPoint cam;
      m_pCamWnd->GetClientRect(&r);
      m_pCamWnd->ClientToScreen(&r);
      ::GetCursorPos(&cam);
      if (cam.x >= r.left && cam.x <= r.right && cam.y >= r.top && cam.y <= r.bottom)
        overCam = TRUE;
    }
  }
  if (overTex)
  {
    int step = (r.bottom - r.top) / 2;
    if (zDelta < 0)
      step = -step;
    CheckScroll(g_qeglobals.d_texturewin.originy - step);
    return TRUE;
  }
  if (m_pCamWnd && overCam)
  {
    if (zDelta > 0)
      CameraWheelMove(-1.0f);
    else
      CameraWheelMove(1.0f);
    return TRUE;
  }
  if (zDelta > 0)
    OnViewZoomin();
  else
    OnViewZoomout();
  return TRUE;
}

FILTER_TOGGLE(OnFilterWorld, d_savedinfo.exclude, 0x10, 0x8155, 0xb)
FILTER_TOGGLE(OnFilterEntities, d_savedinfo.exclude, 0x2, 0x8156, 0xb)
FILTER_TOGGLE(OnFilterCurves, d_savedinfo.exclude, 0x80, 0x8157, 0xb)
FILTER_TOGGLE(OnFilterTranslucent, d_savedinfo.exclude, 0x10000000, 0x8158, 0xb)
FILTER_TOGGLE(OnFilterWater, d_savedinfo.exclude, 0x8, 0x8159, 0xb)
FILTER_TOGGLE(OnFilterCaulk, d_savedinfo.exclude, 0x2000, 0x815a, 0xb)
FILTER_TOGGLE(OnFilterClip, d_savedinfo.exclude, 0x20, 0x815b, 0xb)
FILTER_TOGGLE(OnFilterConnections, d_savedinfo.exclude, 0x4, 0x815c, 0xb)
FILTER_TOGGLE(OnFilterPathNodes, d_savedinfo.exclude2, 0x1, 0x815d, 0xb)
FILTER_TOGGLE(OnFilterPortals, d_savedinfo.exclude2, 0x2, 0xc1, 0xb)
FILTER_TOGGLE(OnFilterActionNodes, d_savedinfo.exclude2, 0x4, 0xc2, 0xb)
FILTER_TOGGLE(OnFilterDecals, d_savedinfo.exclude2, 0x8, 0xcd, 0xb)
FILTER_TOGGLE(OnFilterNonDecals, d_savedinfo.exclude2, 0x400, 0xe3, 0xb)
FILTER_TOGGLE(OnFilterLights, d_savedinfo.exclude, 0x1, 0x815e, 0xb)
FILTER_TOGGLE(OnFilterDetail, d_savedinfo.exclude, 0x40, 0x815f, 0xb)
FILTER_TOGGLE(OnFilterWeaponClip, d_savedinfo.exclude, 0x2000000, 0xc7, 0xb)
FILTER_TOGGLE(OnFilterNonColliding, d_savedinfo.exclude2, 0x10, 0xcf, 0xb)
FILTER_TOGGLE(OnFilterHintSkip, d_savedinfo.exclude, 0x1000, 0x8160, 0xb)
FILTER_TOGGLE(OnFilterEntityModels, d_savedinfo.exclude, 0x40000000, 0x8161, 0xb)
FILTER_TOGGLE(OnFilterTriggers, d_savedinfo.exclude, 0x800000, 0x8163, 0xb)
FILTER_TOGGLE(OnFilterTerrain, d_savedinfo.exclude, 0x8000, 0x8164, 0xb)
FILTER_TOGGLE(OnFilterSky, d_savedinfo.exclude, 0x8000000, 0x8165, 0xb)
FILTER_TOGGLE(OnFilterMantle, d_savedinfo.exclude, 0x80000000, 0x81b0, 0xb)
FILTER_TOGGLE(OnFilterBCSTriggers, d_savedinfo.exclude2, 0x200, 0x81b5, 0xb)
FILTER_TOGGLE(OnFilterEscort, d_savedinfo.exclude2, 0x800, 0x81d4, 0xb)
FILTER_TOGGLE(OnFilterKill, d_savedinfo.exclude2, 0x1000, 0x81dc, 0xb)
FILTER_TOGGLE(OnFilterSpawner, d_savedinfo.exclude2, 0x2000, 0x81d7, 0xb)
FILTER_TOGGLE(OnFilterStopSpawn, d_savedinfo.exclude2, 0x4000, 0x81d9, 0xb)
FILTER_TOGGLE(OnFilterFriendly, d_savedinfo.exclude2, 0x8000, 0x81da, 0xb)
FILTER_TOGGLE(OnFilterAmbient, d_savedinfo.exclude2, 0x10000, 0x81db, 0xb)
FILTER_TOGGLE(OnFilterStaticModels, d_savedinfo.exclude, 0x80000, 0x8166, 0xb)
FILTER_TOGGLE(OnFilterStructural, d_savedinfo.exclude, 0x20000000, 0x8167, 0xb)

void CMainFrame::OnFilterNames()
{
  g_qeglobals.d_savedinfo.exclude2 ^= 0x20;
  if (g_qeglobals.d_savedinfo.exclude2 & 0x20)
    CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), 0x8169, MF_UNCHECKED);
  else
    CheckMenuItem(::GetMenu(g_qeglobals.d_hwndMain), 0x8169, MF_CHECKED);
  Map_BuildBrushData();
  FilterSettings_UpdateChecks(m_pFilterSettings);
  g_nUpdateBits |= 2;
}
FILTER_TOGGLE(OnFilterAI, d_savedinfo.exclude, 0x20000, 0xd7, 0xb)
FILTER_TOGGLE(OnFilterMisc, d_savedinfo.exclude, 0x1000000, 0xdb, 0xb)
FILTER_TOGGLE(OnFilterFuncs, d_savedinfo.exclude, 0x200000, 0xdc, 0xb)
FILTER_TOGGLE(OnFilterInfo, d_savedinfo.exclude, 0x40000, 0xdd, 0xb)
FILTER_TOGGLE(OnFilterWeapons, d_savedinfo.exclude, 0x100000, 0xde, 0xb)
FILTER_TOGGLE(OnFilterAmmoItems, d_savedinfo.exclude, 0x10000, 0xdf, 0xb)
FILTER_TOGGLE(OnFilterAngles, d_savedinfo.exclude, 0x4000, 0x8096, 3)
FILTER_TOGGLE(OnFilterBlocks, d_savedinfo.exclude2, 0x40, 0x8115, 2)
FILTER_TOGGLE(OnFilterCoordinates, d_savedinfo.exclude2, 0x80, 0x80e5, 2)
FILTER_TOGGLE(OnFilterGoalVolumes, d_savedinfo.exclude2, 0x100, 0x81ae, 0xb)

void CMainFrame::OnAdvancedEditDlg()
{
  if (::IsWindowVisible(g_curveDialog.m_hWnd))
    g_curveDialog.ShowWindow(SW_HIDE);
  else
    g_curveDialog.ShowWindow(SW_SHOW);
  g_nUpdateBits |= 1;
}
void CMainFrame::OnVertexEditDlg()
{
  if (::IsWindowVisible(g_VertEditDlg.m_hWnd))
    g_VertEditDlg.ShowWindow(SW_HIDE);
  else
    g_VertEditDlg.ShowWindow(SW_SHOW);
  g_nUpdateBits |= 1;
}
void CMainFrame::OnMiscVehicleGroup()
{
  if (::IsWindowVisible(g_VehicleDlg.m_hWnd))
    g_VehicleDlg.ShowWindow(SW_HIDE);
  else
  {
    ::ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
    g_VehicleDlg.ShowWindow(SW_SHOW);
  }
  g_nUpdateBits |= 1;
}
void CMainFrame::OnReplaceModels()
{
  if (::IsWindowVisible(g_ModelDlg.m_hWnd))
    g_ModelDlg.ShowWindow(SW_HIDE);
  else
    g_ModelDlg.ShowWindow(SW_SHOW);
  g_nUpdateBits |= 1;
}

void CMainFrame::OnTextureFlipX() { Brush_FlipTexture(0); }
void CMainFrame::OnTextureFlipY() { Brush_FlipTexture(1); }
void CMainFrame::OnRotateTexture90() { Brush_RotateTexture(90); }
void CMainFrame::OnPrefabEnter() { Prefab_NextLevel(0); }

// 0x0041d5a0
void CMainFrame::OnPrefabLeave()
{
  if (Prefab_IsEntered())
  {
    if (!ConfirmModified())
      return;
    Prefab_PrevLevel();
  }
}

// 0x0041d5e0 (843 B)
void Map_CheckBrushList(brush_t *brushList, const char *msg)
{
#line 6398
  assert(brushList);
  for (brush_t *brush = brushList->next; brush != brushList; brush = brush->next)
  {
#line 6401
    assertMsg(brush, "%s", msg);
#line 6402
    assertMsg(brush->prev, "%s", msg);
#line 6403
    assertMsg(brush->next, "%s", msg);
#line 6404
    assertMsg(brush->prev->next == brush, "%s", msg);
#line 6405
    assertMsg(brush->next->prev == brush, "%s", msg);
#line 6407
    assertMsg(brush->def, "%s", msg);
#line 6408
    assertMsg(brush->owner, "%s", msg);
#line 6409
    assertMsg(brush->def->owner == brush->owner->def, "%s", msg);
#line 6410
    assertMsg(brush->def->refCount >= 1, "%s", msg);
  }
}

// 0x0041d930 (2083 B)
#define ECLASS_PREFAB 0x10


void Map_CheckEntityList(entityInst_t *entList, const char *msg)
{
  assert(entList);
  for (entityInst_t *ent = entList->next; ent != entList; ent = ent->next)
  {
    assertMsg(ent, "%s", msg);
    assertMsg(ent->prev, "%s", msg);
    assertMsg(ent->next, "%s", msg);
    assertMsg(ent->prev->next == ent, "%s", msg);
    assertMsg(ent->next->prev == ent, "%s", msg);

    assertMsg(ent->def, "%s", msg);
    assertMsg(ent->def->refCount >= 1, "%s", msg);
    assertMsg(ent->def->eclass, "%s", msg);
    if (ent->def->eclass->fixedsize)
    {

      assertMsg(ent->brushes.ownerNext, "%s", msg);
      assertMsg(ent->brushes.ownerPrev, "%s", msg);
      assertMsg(ent->brushes.ownerNext != &ent->brushes, "%s", msg);
      assertMsg(ent->brushes.ownerPrev != &ent->brushes, "%s", msg);
      assertMsg(ent->brushes.ownerNext == ent->brushes.ownerPrev, "%s", msg);

      assertMsg(ent->brushes.ownerNext->def, "%s", msg);
      if (ent->brushes.ownerNext->def->modelFailed)
      {
        assertMsg(ent->modelInst == NULL, "%s", msg);
        assertMsg(ent->prefab == NULL, "%s", msg);
        assertMsg(ent->def->modelClass == NULL, "%s", msg);
      }
      else if (ent->def->eclass->nShowFlags & ECLASS_PREFAB)
      {
        assertMsg(ent->prefab || ent->version != ent->def->version, "%s", msg);
        if (ent->prefab)
        {
          const char *prefabMsg = va("%s - prefab (%.0f %.0f %.0f)", msg, ent->def->origin[0], ent->def->origin[1], ent->def->origin[2]);
          Map_CheckEntityList(ent->prefab, prefabMsg);
          Map_CheckBrushList(&ent->prefab->brushes, prefabMsg);
        }
      }
    }
    else
    {
      assertMsg(ent->brushes.ownerNext, "%s", msg);
      assertMsg(ent->brushes.ownerPrev, "%s", msg);
      if (strcmp(ent->def->eclass->name, "worldspawn"))
      {

        assertMsg(ent->brushes.ownerNext != &ent->brushes, "%s", msg);
        assertMsg(ent->brushes.ownerPrev != &ent->brushes, "%s", msg);
      }
    }
  }
}
// 0x0041e160 (63 B)
void Map_CheckConsistency(const char *msg)
{
  Map_CheckBrushList(&active_brushes, va("%s - active_brushes", msg));
  Map_CheckBrushList(&selected_brushes, va("%s - active_brushes", msg));
  Map_CheckEntityList(&entityInsts, msg);
}

