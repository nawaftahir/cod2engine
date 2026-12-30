#pragma once

#include "ui_shared.h"

struct PlayerProfileStatus
{
	int sortDir;
	int displayProfile[64];
};

struct UI_Component_data_t
{
	float screenWidth;
	float screenHeight;
	float charWidth;
	float charHeight;
	float scrollBarSize;
	Material *cursor;
	vec2_t cursorPos;
	qboolean hideCursor;
	Material *filledCircle;
	int consoleReason;
	char findText[128];
};

struct ConversionArguments
{
	int argCount;
	const char *args[9];
};

struct sharedUiInfo_t
{
	struct CachedAssets_t assets;
	struct modInfo_t modList[64];
	int modCount;
	int modIndex;
	const char *movieList[256];
	int movieCount;
	int movieIndex;
	int previewMovie;
};

struct savegameInfo
{
	const char *savegameFile;
	const char *savegameName;
	const char *imageName;
	const char *mapName;
	const char *savegameInfoText;
	const char *time;
	const char *date;
	qtime_t tm;
};

typedef struct savegameStatus_s savegameStatus_t;
struct savegameStatus_s
{
	int sortKey;
	int sortDir;
	int displaySavegames[256];
};

struct uiInfo_t
{
	displayContextDef_t uiDC;
	struct savegameInfo savegameList[512];
	int savegameCount;
	savegameStatus_t savegameStatus;
	int playerProfileCount;
	const char *playerProfileName[64];
	struct PlayerProfileStatus playerProfileStatus;
	int timeIndex;
	int previousTimes[4];
	Material *sshotImage;
	char sshotImageName[64];
};
