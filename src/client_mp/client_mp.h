#pragma once

#include "../qcommon/qcommon.h"
#include "../renderer/tr_public.h"
#include "../cgame_mp/cg_public_mp.h"
#include "../ui/ui_shared.h"
#include "../stringed/stringed_public.h"

enum connstate_t
{
	CA_DISCONNECTED = 0,
	CA_CINEMATIC = 1,
	CA_LOGO = 2,
	CA_CONNECTING = 3,
	CA_CHALLENGING = 4,
	CA_CONNECTED = 5,
	CA_LOADING = 6,
	CA_PRIMED = 7,
	CA_ACTIVE = 8
};

enum uiMenuCommand_t
{
	UIMENU_NONE = 0,
	UIMENU_MAIN = 1,
	UIMENU_INGAME = 2,
	UIMENU_NEED_CD = 3,
	UIMENU_BAD_CD_KEY = 4,
	UIMENU_TEAM = 5,
	UIMENU_PREGAME = 6,
	UIMENU_POSTGAME = 7,
	UIMENU_WM_QUICKMESSAGE = 8,
	UIMENU_WM_AUTOUPDATE = 9,
	UIMENU_SCRIPT_POPUP = 10,
	UIMENU_SCRIPT_POPUP_NO_MOUSE = 11,
	UIMENU_PLAYER_PROFILE = 12
};

enum snd_stopsounds_arg_t
{
	SND_STOP_ALL = 0,
	SND_KEEP_REVERB = 1,
	SND_KEEP_MUSIC = 2,
	SND_KEEP_AMBIENT = 4,
	SND_KEEP_MUSIC_AND_AMBIENT = 6,
	SND_STOP_STREAMED = 8,
	SND_KEEP_CHANNEL_VOLUMES = 16
};

enum msgwnd_mode_t
{
	MWM_TOPDOWN = 0,
	MWM_TOPDOWN_REVERSED = 1,
	MWM_BOTTOMUP = 2,
	MWM_BOTTOMUP_CENTERED = 3
};

struct MessageLine
{
	short textBuffer[78];
	int startTime;
	int endTime;
};

struct MessageWindow
{
	MessageLine *lines;
	int current_line;
	int count;
	int padding;
	int scrolltime;
	int fadein;
	int fadeout;
};

struct MessageBuffer
{
	MessageWindow gamemsg;
	MessageLine gamemsg_lines[8];
	MessageWindow boldgamemsg;
	MessageLine boldgamemsg_lines[8];
	MessageWindow subtitle;
	MessageLine subtitle_lines[8];
	MessageWindow minicon;
	MessageLine minicon_lines[100];
};

struct Console
{
	qboolean initialized;
	short textBuffer[65536];
	int currentLine;
	int lineOffset;
	int display;
	print_msg_type_t prevType;
	int linewidth;
	int totallines;
	byte outputVisible;
	vec2_t screenMin;
	vec2_t screenMax;
	MessageBuffer *messageBuffer;
	MessageBuffer messageBufferArray[1];
	vec4_t color;
};

struct clientDebug_t
{
	int maxStrings;
	int numStrings;
	trDebugString_t *strings;
	byte *stringFromServer;
	int maxLines;
	int numLines;
	trDebugLine_t *lines;
	byte *lineFromServer;
	int *lineDuration;
};

struct clientLogo_t
{
	int startTime;
	int duration;
	int fadein;
	int fadeout;
	Material *material[2];
};

struct clSnapshot_t
{
	qboolean valid;
	int snapFlags;
	int serverTime;
	int messageNum;
	int deltaNum;
	int ping;
	int cmdNum;
	playerState_t ps;
	int numEntities;
	int numClients;
	int parseEntitiesNum;
	int parseClientsNum;
	int serverCommandNum;
};

struct outPacket_t
{
	int p_cmdNumber;
	int p_serverTime;
	int p_realtime;
};

struct qkey_t
{
	qboolean down;
	int repeats;
	char *binding;
};

struct serverAddress_t
{
	byte ip[4];
	unsigned short port;
};

struct serverInfo_t
{
	netadr_t adr;
	byte netType;
	byte clients;
	byte maxClients;
	byte dirty;
	byte allowAnonymous;
	byte bPassword;
	byte pure;
	char friendlyfire;
	char killcam;
	char consoleDisabled;
	byte hardware;
	byte mod;
	byte voice;
	byte pb;
	byte requestCount;
	short minPing;
	short maxPing;
	short ping;
	char hostName[32];
	char mapName[32];
	char game[24];
	char gameType[16];
};

struct uiClientState_t
{
	connstate_t connState;
	int connectPacketCount;
	int clientNum;
	char servername[1024];
	char updateInfoString[1024];
	char messageString[1024];
};

struct ping_t
{
	netadr_t adr;
	int start;
	int time;
	char info[1024];
};

struct ClientVoicePacket_t
{
	int dataSize;
	byte data[256];
};

struct clientActive_t
{
	byte active;
	int keyCatchers;
	byte displayHUDWithKeycatchUI;
	byte cgameInitialized;
	byte cgameInitCalled;
	byte usingAds;
	int frameActiveClientCount;
	int frameClientIndex;
	int timeoutcount;
	struct clSnapshot_t snap;
	int serverTime;
	int oldServerTime;
	int oldFrameServerTime;
	int serverTimeDelta;
	int oldSnapServerTime;
	qboolean extrapolatedSnapshot;
	qboolean newSnapshots;
	struct gameState_t gameState;
	char mapname[64];
	int parseEntitiesNum;
	int parseClientsNum;
	int mouseDx[2];
	int mouseDy[2];
	int mouseIndex;
	byte stanceHeld;
	int stancePosition;
	int stanceTime;
	int cgameUserCmdValue;
	int cgameUserHoldableValue;
	qboolean cgameInShellshock;
	float cgameSensitivity;
	float cgameMaxPitchSpeed;
	float cgameMaxYawSpeed;
	vec3_t cgameKickAngles;
	vec3_t viewangles;
	int serverId;
	vec4_t color_allies;
	vec4_t color_axis;
	int skelTimeStamp;
	int skelMemPos;
	char skelMemory[262144];
	char *skelMemoryStart;
	byte allowedAllocSkel;
	usercmd_t cmds[128];
	int cmdNumber;
	outPacket_t outPackets[32];
	clSnapshot_t snapshots[32];
	entityState_t entityBaselines[1024];
	entityState_t parseEntities[2048];
	clientState_t parseClients[2048];
	qboolean corruptedTranslationFile;
	char translationVersion[256];
	ClientVoicePacket_t voicePackets[10];
	int voicePacketCount;
	int voicePacketLastTransmit;
};

struct clientStatic_t
{
	qboolean quit;
	qboolean hunkUsersStarted;
	char servername[256];
	qboolean rendererStarted;
	qboolean soundStarted;
	qboolean uiStarted;
	int frametime;
	int realtime;
	int realFrametime;
	struct clientLogo_t logo;
	int numlocalservers;
	serverInfo_t localServers[128];
	qboolean waitglobalserverresponse;
	int numglobalservers;
	serverInfo_t globalServers[20000];
	int numfavoriteservers;
	serverInfo_t favoriteServers[128];
	int pingUpdateSource;
	netadr_t updateServer;
	char updateChallenge[1024];
	char updateInfoString[1024];
	netadr_t authorizeServer;
	Material *whiteMaterial;
	Material *consoleMaterial;
	Font_s *consoleFont;
	char autoupdateServerNames[5][64];
	netadr_t autoupdateServer;
	struct vidConfig_t vidConfig;
	struct clientDebug_t debug;

	qboolean wwwDlDisconnected;
	char downloadName[256];
	char downloadTempName[256];
	char originalDownloadName[64];
	qboolean downloadRestart;
	int downloadFlags;
	qboolean wwwDlInProgress;
	fileHandle_t download;
	int downloadBlock;
	int downloadSize;
	char downloadList[1024];
};

struct ConDrawInputGlob
{
	int matchCount;
	const char *inputText;
	int inputTextLen;
	byte hasExactMatch;
	float x;
	float y;
	float leftX;
	float fontHeight;
};

struct ScreenPlacementGlob
{
	vec2_t scaleVirtualToReal;
	vec2_t scaleVirtualToFull;
	vec2_t scaleRealToVirtual;
	float virtualScreenOffsetX;
	vec2_t virtualViewableMin;
	vec2_t virtualViewableMax;
	vec2_t realViewportSize;
	vec2_t realViewableMin;
	vec2_t realViewableMax;
	float subScreenLeft;
};

struct kbutton_t
{
	int down[2];
	unsigned int downtime;
	unsigned int msec;
	byte active;
	byte wasPressed;
};

struct keyname_t
{
	char *name;
	int keynum;
};

struct PlayerKeyState
{
	field_t chatField;
	qboolean chat_team;
	qboolean key_overstrikeMode;
	qboolean anykeydown;
	qkey_t keys[256];
};

struct clientConnection_t
{
	connstate_t state;
	int qport;
	int clientNum;
	int lastPacketSentTime;
	int lastPacketTime;
	netadr_t serverAddress;
	int connectTime;
	int connectPacketCount;
	char serverMessage[256];
	int challenge;
	int checksumFeed;
	int reliableSequence;
	int reliableAcknowledge;
	char reliableCommands[128][1024];
	int serverMessageSequence;
	int serverCommandSequence;
	int lastExecutedServerCommand;
	char serverCommands[128][1024];
	char demoName[64];
	qboolean demorecording;
	qboolean demoplaying;
	qboolean isTimeDemo;
	qboolean demowaiting;
	qboolean firstDemoFrameSkipped;
	fileHandle_t demofile;
	fileHandle_t timeDemoLog;
	int timeDemoFrames;
	int timeDemoStart;
	int timeDemoPrev;
	int timeDemoBaseTime;
	netchan_t netchan;
	netProfileInfo_t *pOOBProf;
};

typedef struct statmonitor_s statmonitor_t;
struct statmonitor_s
{
	int endtime;
	Material *material;
};

#define COD2_ASSERT_FIELD(T, field, off) \
	typedef char cod2_off_assert[(offsetof(T, field) == (off)) ? 1 : -1]

#define COD2_ASSERT_SIZE(T, size) \
	typedef char cod2_size_assert[(sizeof(T) == (size)) ? 1 : -1]

extern char cl_cdkey[34];
extern char cl_cdkeychecksum[5];
