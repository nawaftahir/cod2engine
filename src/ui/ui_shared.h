#pragma once

#include "../qcommon/qcommon.h"
#include "../renderer/tr_public.h"
#include "../universal/com_sndalias.h"

struct itemDef_s;
struct menuDef_t;
struct listBoxDef_s;
struct multiDef_s;

struct ItemKeyHandler
{
	int key;
	const char *action;
	ItemKeyHandler *next;
};

struct CachedAssets_t
{
	Material *scrollBarArrowUp;
	Material *scrollBarArrowDown;
	Material *scrollBarArrowLeft;
	Material *scrollBarArrowRight;
	Material *scrollBar;
	Material *scrollBarThumb;
	Material *sliderBar;
	Material *sliderThumb;
	Material *whiteMaterial;
	Material *cursor;
	Font_s *bigFont;
	Font_s *smallFont;
	Font_s *consoleFont;
	Font_s *boldFont;
	Font_s *textFont;
	Font_s *extraBigFont;
	snd_alias_list_t *itemFocusSound;
};

struct MenuList
{
	int menuCount;
	menuDef_t **menus;
};

typedef struct columnInfo_s columnInfo_t;
struct columnInfo_s
{
	int pos;
	int width;
	int maxChars;
};

typedef struct displayContextDef_s displayContextDef_t;
struct displayContextDef_s
{
	float bias;
	int realTime;
	int frameTime;
	int cursorx;
	int cursory;
	qboolean debug;
	int screenWidth;
	int screenHeight;
	float screenAspect;
	float FPS;
	float blurRadiusOut;
#ifdef COD2SP
	menuDef_t *Menus[64];
#else
	menuDef_t *Menus[128];
#endif
	int menuCount;
	menuDef_t *menuStack[16];
	int openMenuCount;
};

typedef struct editFieldDef_s editFieldDef_t;
struct editFieldDef_s
{
	float minVal;
	float maxVal;
	float defVal;
	float range;
	int maxChars;
	qboolean maxCharsGotoNext;
	int maxPaintChars;
	int paintOffset;
};

union itemDefData_t
{
	listBoxDef_s *listBox;
	editFieldDef_t *editField;
	multiDef_s *multi;
	const char *enumDvarName;
	void *data;
};

typedef struct listBoxDef_s listBoxDef_t;
struct listBoxDef_s
{
	int startPos[4];
	int endPos[4];
	int drawPadding;
	int cursorPos[4];
	float elementWidth;
	float elementHeight;
	int elementStyle;
	int numColumns;
	columnInfo_t columnInfo[16];
	const char *doubleClick;
	qboolean notselectable;
	qboolean noScrollBars;
};

struct modInfo_t
{
	const char *modName;
	const char *modDescr;
};

typedef struct multiDef_s multiDef_t;
struct multiDef_s
{
	const char *dvarList[32];
	const char *dvarStr[32];
	float dvarValue[32];
	int count;
	qboolean strDef;
};

typedef struct rectDef_s rectDef_t;
typedef rectDef_t UiRectangle;
struct rectDef_s
{
	float x;
	float y;
	float w;
	float h;
	int horzAlign;
	int vertAlign;
};

struct Window
{
	UiRectangle rect[4];
	UiRectangle rectClient[4];
	const char *name;
	const char *group;
	const char *cinematicName;
	int cinematic;
	int style;
	int border;
	int ownerDraw;
	int ownerDrawFlags;
	float borderSize;
	int staticFlags;
	int dynamicFlags[4];
	UiRectangle rectEffects0[4];
	UiRectangle rectEffects1[4];
	int offsetTime[4];
	int nextTime;
	vec4_t foreColor;
	vec4_t backColor;
	vec4_t borderColor;
	vec4_t outlineColor;
	Material *background;
};

typedef struct itemDef_s itemDef_t;
struct itemDef_s
{
	Window window;
	UiRectangle textRect[4];
	int type;
	int dataType;
	int alignment;
	int fontEnum;
	int textalignment;
	float textalignx;
	float textaligny;
	float textscale;
	int textStyle;
	const char *text;
	qboolean textSavegameInfo;
	menuDef_t *parent;
	const char *mouseEnterText;
	const char *mouseExitText;
	const char *mouseEnter;
	const char *mouseExit;
	const char *action;
	const char *onAccept;
	const char *onFocus;
	const char *leaveFocus;
	const char *dvar;
	const char *dvarTest;
	ItemKeyHandler *onKey;
	const char *enableDvar;
	int dvarFlags;
	snd_alias_list_t *focusSound;
	float special;
	int cursorPos[4];
	itemDefData_t typeData;
	int imageTrack;
};

struct menuDef_t
{
	Window window;
	const char *font;
	qboolean fullScreen;
	int itemCount;
	int fontIndex;
	int cursorItem[4];
	int fadeCycle;
	float fadeClamp;
	float fadeAmount;
	float fadeInAmount;
	float blurRadius;
	const char *onOpen;
	const char *onClose;
	const char *onESC;
	ItemKeyHandler *onKey;
	const char *soundName;
	int imageTrack;
	vec4_t focusColor;
	vec4_t disableColor;
	itemDef_t **items;
};

struct bind_t
{
	char *command;
	int defaultbind1;
	int defaultbind2;
	int bind1;
	int bind2;
};

struct commandDef_t
{
	const char *name;
	void (*handler)();
};

typedef struct keywordHash_s keywordHash_t;
struct keywordHash_s
{
	char *keyword;
	qboolean (*func)();
	keywordHash_s *next;
};

struct loadAssets_t
{
	snd_alias_list_t *menuEnterSound;
	snd_alias_list_t *menuExitSound;
	snd_alias_list_t *menuBuzzSound;
	float fadeClamp;
	int fadeCycle;
	float fadeAmount;
	float fadeInAmount;
	float shadowX;
	float shadowY;
	vec4_t shadowColor;
	float shadowFadeClamp;
};

typedef struct scrollInfo_s scrollInfo_t;
struct scrollInfo_s
{
	int nextScrollTime;
	int nextAdjustTime;
	int adjustValue;
	int scrollKey;
	float xStart;
	float yStart;
	itemDef_t *item;
	qboolean scrollDir;
};

typedef struct stringDef_s stringDef_t;
struct stringDef_s
{
	struct stringDef_s *next;
	const char *str;
};
