#pragma once

#include "../qcommon/qcommon.h"
#include "../renderer/tr_public.h"
#include "../cgame/cg_public.h"
#include "../ui/ui_shared.h"
#include "../stringed/stringed_public.h"

enum connstate_t
{
	CA_DISCONNECTED = 0,
	CA_CINEMATIC = 1,
	CA_LOGO = 2,
	CA_LOADING = 3,
	CA_ACTIVE = 4,
	CA_MAP_RESTART = 5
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
	int messageIndex;
	short textBuffer[78];
	int typingStartTime;
	int displayLength;
	int displayFlags;
};

struct Message
{
	int duration;
	int endTime;
	int startTime;
};

struct MessageWindow
{
	struct MessageLine *lines;
	struct Message *messages;
	int lineIndex;
	int messageIndex;
	int count;
	int padding;
	int scrolltime;
	int fadein;
	int fadeout;
	int typingLineIndex;
};

struct MessageBuffer
{
	struct MessageWindow gamemsgWindow;
	struct MessageLine gamemsg_lines[9];
	struct Message gameMsgs[9];
	struct MessageWindow boldmsgWindow;
	struct MessageLine boldgamemsg_lines[9];
	struct Message boldMsgs[9];
	struct MessageWindow subtitle;
	struct MessageLine subtitle_lines[10];
	struct Message subtitleMsgs[10];
	struct MessageWindow minicon;
	struct MessageLine minicon_lines[100];
	struct Message miniconMsgs[100];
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
	struct MessageBuffer *messageBuffer;
	struct MessageBuffer messageBufferArray[1];
	vec4_t color;
};

struct SunLightParseParams
{
	char name[64];
	float ambientScale;
	vec3_t ambientColor;
	float diffuseFraction;
	float sunLight;
	vec3_t sunColor;
	vec3_t diffuseColor;
	byte diffuseColorHasBeenSet;
	vec3_t angles;
};

struct clientDebug_t
{
	qboolean prevFromServer;
	qboolean fromServer;
	int maxStrings;
	int numStrings;
	struct trDebugString_t *strings;
	byte *stringFromServer;
	int *stringDuration;
	int maxLines;
	int numLines;
	struct trDebugLine_t *lines;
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
	int cmdNum;
	playerState_t ps;
	int numEntities;
	int parseEntitiesNum;
	int serverCommandNum;
};

struct qkey_t
{
	qboolean down;
	int repeats;
	char *binding;
};

struct clientActive_t
{
	byte cgameInitialized;
	byte cgameInitCalled;
	byte isLoadComplete;
	int keyCatchers;
	byte displayHUDWithKeycatchUI;
	struct clSnapshot_t snap;
	int serverTime;
	unsigned short configstrings[2048];
	char mapname[64];
	byte usingAds;
	int parseEntitiesNum;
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
	float cgameGunPitch;
	float cgameGunYaw;
	float cgameGunXOfs;
	float cgameGunYOfs;
	float cgameGunZOfs;
	vec3_t viewangles;
	usercmd_t cmds[64];
	int cmdNumber;
	int cmdNumberAcknowledge;
	qboolean bCmdForceValues;
	int iForceButtons;
	int iForceWeapon;
	int forceOffhand;
	int skelTimeStamp;
	int skelMemPos;
	char skelMemory[524288];
	char *skelMemoryStart;
	byte allowedAllocSkel;
	struct clSnapshot_t snapshots[1];
	int parseEntityNums[2048];
};

struct clientStatic_t
{
	qboolean quit;
	char servername[256];
	qboolean rendererStarted;
	qboolean soundStarted;
	qboolean uiStarted;
	int frametime;
	int animFrametime;
	int realtime;
	int realFrametime;
	struct clientLogo_t logo;
	Font_s *consoleFont;
	byte demoplaying;
	byte demoPending;
	byte demorecording;
	byte isTimeDemo;
	char demoName[64];
	fileHandle_t demofile;
	void *demobuf;
	fileHandle_t timeDemoLog;
	int timeDemoFrames;
	int timeDemoStart;
	int timeDemoPrev;
	int timeDemoBaseTime;
	struct vidConfig_t vidConfig;
	Material *whiteMaterial;
	Material *consoleMaterial;
	struct clientDebug_t debug;
	vec3_t renderForward;
	vec3_t renderPos;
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

struct clientConnection_t
{
	connstate_t state;
	int lastPacketTime;
	int challenge;
	int reliableSequence;
	int reliableAcknowledge;
	char reliableCommands[256][1024];
	int serverMessageSequence;
	serverCommands_t serverCommands;
};

struct statmonitor_s
{
	int endtime;
	Material *material;
};
typedef statmonitor_s statmonitor_t;
