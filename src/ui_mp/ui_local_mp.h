#pragma once

#include "../ui/ui_shared.h"
#include "../client_mp/client_mp.h"

enum sscType_t
{
	SSC_STRING = 0,
	SSC_YESNO = 1
};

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

struct gameTypeInfo
{
	const char *gameType;
	const char *gameTypeName;
};

struct mapInfo
{
	const char *mapName;
	const char *mapLoadName;
	const char *imageName;
	const char *opponentName;
	int teamMembers;
	int typeBits;
	int cinematic;
	int timeToBeat[32];
	Material *levelShot;
	qboolean active;
};

struct pendingServer_t
{
	char adrstr[64];
	char name[64];
	int startTime;
	int serverNum;
	qboolean valid;
};

struct pendingServerStatus_t
{
	int num;
	pendingServer_t server[16];
};

struct pinglist_t
{
	char adrstr[64];
	int start;
};

typedef struct serverFilter_s serverFilter_t;
struct serverFilter_s
{
	const char *description;
	const char *basedir;
};

typedef struct serverStatus_s serverStatus_t;
struct serverStatus_s
{
	pinglist_t pingList[16];
	int numqueriedservers;
	int currentping;
	int nextpingtime;
	int maxservers;
	int refreshtime;
	int numServers;
	int sortKey;
	int sortDir;
	int lastCount;
	qboolean refreshActive;
	int currentServer;
	int displayServers[20000];
	int numDisplayServers;
	int serverCount;
	int numPlayersOnServers;
	int nextDisplayRefresh;
	int nextSortTime;
	Material *currentServerPreview;
	int currentServerCinematic;
	int motdLen;
	int motdWidth;
	int motdPaintX;
	int motdPaintX2;
	int motdOffset;
	int motdTime;
	char motd[1024];
};

struct serverStatusDvar_t
{
	const char *name;
	const char *altName;
	sscType_t type;
};

struct serverStatusInfo_t
{
	char address[64];
	const char *lines[128][4];
	char text[1024];
	char pings[192];
	int numLines;
};

struct sharedUiInfo_t
{
	struct CachedAssets_t assets;
	int playerCount;
	char playerNames[64][32];
	char teamNames[64][32];
	int playerClientNums[64];
	int numGameTypes;
	gameTypeInfo gameTypes[32];
	int numJoinGameTypes;
	gameTypeInfo joinGameTypes[32];
	int mapCount;
	mapInfo mapList[128];
	Material *serverHardwareIconList[8];
	modInfo_t modList[64];
	int modCount;
	int modIndex;
	const char *movieList[256];
	int movieCount;
	int movieIndex;
	int previewMovie;
	serverStatus_t serverStatus;
	char serverStatusAddress[64];
	serverStatusInfo_t serverStatusInfo;
	int nextServerStatusRefresh;
	struct pendingServerStatus_t pendingServerStatus;
};

struct uiInfo_t
{
	displayContextDef_t uiDC;
	int myTeamCount;
	int playerRefresh;
	int playerIndex;
	int playerProfileCount;
	const char *playerProfileName[64];
	struct PlayerProfileStatus playerProfileStatus;
	int timeIndex;
	int previousTimes[4];
	uiMenuCommand_t currentMenuType;
	char findPlayerName[960];
	char foundPlayerServerAddresses[16][64];
	char foundPlayerServerNames[17][64];
	int numFoundPlayerServers;
	int nextFindPlayerRefresh;
};
