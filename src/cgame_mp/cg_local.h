#pragma once

#include "../client_mp/client_mp.h"
#include "../ui_mp/ui_local_mp.h"
#include "../snd_local.h"
#include "../EffectsCore/FxCamera.h"
#include "../EffectsCore/FxHelper.h"

enum leType_t
{
	LE_MOVING_TRACER = 0
};

enum listColumnTypes_t
{
	LCT_NAME = 0,
	LCT_CLAN = 1,
	LCT_SCORE = 2,
	LCT_DEATHS = 3,
	LCT_PING = 4,
	LCT_STATUS_ICON = 5,
	LCT_TALKING_ICON = 6,
	LCT_NUM = 7
};

typedef void (*Free_t)(void *, int);

typedef void * (*MantleAnimAlloc)(int);

typedef unsigned short scr_string_t;

typedef vec3_t GfxPackedVector;

struct FxBoltInfo
{
	int dobjHandle;
	int boneIndex;
};

struct FxImpactTable
{
	const char *name;
	struct EffectTemplate **table;
};

union GfxColor
{
	unsigned int packed;
	byte array[4];
};

struct GfxWorldVertex
{
	vec3_t xyz;
	GfxPackedVector normal;
	union GfxColor color;
	vec2_t texCoord;
	vec2_t lmapCoord;
	GfxPackedVector binormal;
	GfxPackedVector tangent;
};

struct MarkPoly
{
	struct MarkPoly *prevMark;
	struct MarkPoly *nextMark;
	int lastFrameDrawn;
	vec3_t origin;
	float radius;
	Material *mtlHandle;
	unsigned short lmapIndex;
	byte vertCount;
	GfxWorldVertex verts[9];
};

struct MemoryFile
{
	byte *buffer;
	int bufferSize;
	int bytesUsed;
	byte errorOnOverflow;
	byte memoryOverflow;
	void (*archiveProc)();
};

struct cameraShake_t
{
	int time;
	float scale;
	float length;
	float radius;
	vec3_t src;
	float size;
	float rumbleScale;
};

struct cgMedia_t
{
	Material *whiteMaterial;
	Material *softLineMaterial;
	Material *softLineHMaterial;
	Material *teamStatusBar;
	Material *voiceChatMaterial;
	Material *balloonMaterial;
	Material *connectionMaterial;
	Material *youInKillCamMaterial;
	Material *tracerMaterial;
	Material *lagometerMaterial;
	Material *hintMaterials[133];
	Material *stanceMaterials[4];
	Material *objectiveMaterials[1];
	Material *friendMaterials[2];
	Material *damageMaterial;
	Material *mantleHint;
	Font_s *smallDevFont;
	Font_s *bigDevFont;
	snd_alias_list_t *noAmmoSound;
	snd_alias_list_t *landDmgSound;
	snd_alias_list_t *teleInSound;
	snd_alias_list_t *grenadeBounceSound[23];
	snd_alias_list_t *grenadeExplodeSound[23];
	snd_alias_list_t *rocketExplodeSound[23];
	snd_alias_list_t *bulletHitSmallSound[23];
	snd_alias_list_t *shotgunHitSound[23];
	snd_alias_list_t *bulletHitLargeSound[23];
	snd_alias_list_t *stepRunSound[23];
	snd_alias_list_t *stepRunSoundPlayer[23];
	snd_alias_list_t *stepWalkSound[23];
	snd_alias_list_t *stepWalkSoundPlayer[23];
	snd_alias_list_t *stepProneSound[23];
	snd_alias_list_t *stepProneSoundPlayer[23];
	snd_alias_list_t *landSound[23];
	snd_alias_list_t *landSoundPlayer[23];
	snd_alias_list_t *runningEquipmentSound;
	snd_alias_list_t *runningEquipmentSoundPlayer;
	snd_alias_list_t *walkingEquipmentSound;
	snd_alias_list_t *walkingEquipmentSoundPlayer;
	snd_alias_list_t *foliageMovement;
	snd_alias_list_t *bulletWhizby;
	snd_alias_list_t *meleeSwingLarge;
	snd_alias_list_t *meleeSwingSmall;
	snd_alias_list_t *meleeHit;
	snd_alias_list_t *meleeHitOther;
	snd_alias_list_t *playerHeartBeatSound;
	snd_alias_list_t *playerBreathInSound;
	snd_alias_list_t *playerBreathOutSound;
	snd_alias_list_t *playerBreathGaspSound;
	snd_alias_list_t *playerSwapOffhand;
	Material *checkbox_clear;
	Material *checkbox_checked;
	Material *checkbox_fail;
	Material *compassping_friendlyfiring;
	Material *compassping_friendlyyelling;
	Material *compassping_enemyfiring;
	Material *compassping_enemyyelling;
	Material *compassping_grenade;
	Material *compassping_explosion;
	Material *grenadeIcon;
	Material *grenadePointer;
	FxImpactTable *fx;
	struct EffectTemplate *fxNoBloodFleshHit;
};

struct compassactor_t
{
	int iLastUpdate;
	vec2_t vLastPos;
	float fLastYaw;
	int pingTime;
	int beginFadeTime;
	byte enemy;
};

struct playerEntity_t
{
	float fLastWeaponPosFrac;
	qboolean bPositionToADS;
	vec3_t vPositionLastOrg;
	float fLastIdleFactor;
	vec3_t vLastMoveOrg;
	vec3_t vLastMoveAng;
};

struct score_t
{
	int client;
	int score;
	int ping;
	int deaths;
	int team;
	Material *hStatusIcon;
};

struct shellshock_parms_t
{
	struct { int fadeTime; float kickRate; float kickRadius; } view;
	struct { int fadeTime; int effectTime; } screenBlend;
	struct { qboolean use; int fadeInTime; int fadeOutTime; float drylevel; float wetlevel; char roomtype[16]; float channelvolume[11]; int modEndDelay; int loopFadeTime; int loopEndDelay; } sound;
	struct { qboolean use; int fadeTime; float sensitivity; float maxPitchSpeed; float maxYawSpeed; } mouse;
};

struct shellshock_t
{
	const shellshock_parms_t *parms;
	int startTime;
	int duration;
	int loopEndTime;
	float sensitivity;
	vec2_t viewDelta;
	qboolean hasSavedScreen;
};

typedef struct centity_s centity_t;
struct centity_s
{
	entityState_t currentState;
	entityState_t nextState;
	byte nextValid;
	byte cullIn;
	byte bMuzzleFlash;
	byte bTrailMade;
	int previousEventSequence;
	int miscTime;
	vec3_t lerpOrigin;
	vec3_t lerpAngles;
	vec3_t lightingOrigin;
	int dl_time;
	Material *voiceChatSprite;
	int voiceChatSpriteTime;
	struct XAnimTree_s *tree;
	int localClientNum;
};

typedef struct localEntity_s localEntity_t;
struct localEntity_s
{
	struct localEntity_s *prev;
	struct localEntity_s *next;
	leType_t leType;
	int endTime;
	trajectory_t pos;
	float color[4];
	float tracerClipDist;
	struct GfxEntity refEntity;
};

struct viewDamage_t
{
	int time;
	int duration;
	vec_t yaw;
};

struct cg_t
{
	int clientFrame;
	int clientNum;
	DemoType demoType;
	CubemapShot cubemapShot;
	int cubemapSize;
	qboolean renderScreen;
	int latestSnapshotNum;
	int latestSnapshotTime;
	snapshot_t *snap;
	snapshot_t *nextSnap;
	snapshot_t activeSnapshots[2];
	float frameInterpolation;
	int frametime;
	int time;
	int oldTime;
	int physicsTime;
	qboolean mapRestart;
	qboolean renderingThirdPerson;
	playerState_t predictedPlayerState;
	centity_t predictedPlayerEntity;
	struct playerEntity_t playerEntity;
	int predictedErrorTime;
	vec3_t predictedError;
	float stepChange;
	int stepTime;
	float landChange;
	int landTime;
	vec3_t autoAnglesSlow;
	vec3_t autoAxisSlow[3];
	vec3_t autoAngles;
	vec3_t autoAxis[3];
	vec3_t autoAnglesFast;
	vec3_t autoAxisFast[3];
	refdef_t refdef;
	vec3_t refdefViewAngles;
	vec3_t swayViewAngles;
	vec3_t swayAngles;
	vec3_t swayOffset;
	int iEntityLastType[1024];
	struct XModel *pEntityLastXModel[1024];
	float zoomSensitivity;
	char infoScreenText[1024];
	char objectiveText[1024];
	char scriptMainMenu[256];
	int scoresRequestTime;
	int numScores;
	int teamScores[4];
	int teamPings[4];
	int teamPlayers[4];
	score_t scores[64];
	qboolean showScores;
	int scoreFadeTime;
	int scoresTop;
	qboolean scoresOffBottom;
	int firstLineVisible;
	int lastLineVisible;
	char killerName[32];
	char spectatorList[1024];
	int spectatorLen;
	float spectatorWidth;
	int spectatorTime;
	int spectatorPaintX;
	int spectatorPaintX2;
	int spectatorOffset;
	int spectatorPaintLen;
	qboolean showItems;
	int itemFadeTime;
	int centerPrintTime;
	int centerPrintCharWidth;
	char centerPrint[1024];
	int centerPrintLines;
	int centerPrintPriority;
	int fadeTime;
	float fadeRate;
	vec4_t fadeColor1;
	vec4_t fadeColor2;
	int drawHud;
	int crosshairClientNum;
	int crosshairClientTime;
	int crosshairPowerupNum;
	int crosshairPowerupTime;
	int identifyClientNum;
	int identifyClientHealth;
	int identifyNextTime;
	int cursorHintIcon;
	int cursorHintTime;
	int cursorHintFade;
	int cursorHintString;
	int lastClipFlashTime;
	int lastHealthPulseTime;
	int lastHealthLerpDelay;
	int lastHealthClient;
	float lastHealth;
	float healthOverlayFromAlpha;
	float healthOverlayToAlpha;
	int healthOverlayPulseTime;
	int healthOverlayPulseDuration;
	int healthOverlayPulsePhase;
	byte healthOverlayHurt;
	int healthOverlayLastHitTime;
	float healthOverlayOldHealth;
	int healthOverlayPulseIndex;
	int proneBlockedEndTime;
	int lastStance;
	int lastStanceChangeTime;
	int lastStanceFlashTime;
	int powerupActive;
	int powerupTime;
	int attackerTime;
	int voiceTime;
	int weaponSelect;
	int weaponSelectTime;
	int weaponAnimation;
	int weaponAnimationTime;
	float fWeapSelectFrac[3];
	int iWeapSelectLastDrawTime;
	int equippedOffHand;
	viewDamage_t viewDamage[8];
	int damageTime;
	float damageX;
	float damageY;
	float damageValue;
	float viewFade;
	qboolean nomarks;
	int weapIdleTime;
	float headYaw;
	float headEndPitch;
	float headEndYaw;
	int headEndTime;
	float headStartPitch;
	float headStartYaw;
	int headStartTime;
	int v_dmg_time;
	float v_dmg_pitch;
	float v_dmg_roll;
	float fBobCycle;
	float xyspeed;
	int nextOrbitTime;
	struct GfxEntity testModelEntity;
	char testModelName[64];
	qboolean testGun;
	char testFxName[64];
	vec3_t testFxPos;
	int testFxTime;
	int testFxRespawnTime;
	vec3_t kickAVel;
	vec3_t kickAngles;
	vec3_t offsetAngles;
	vec2_t vKickScatter;
	vec2_t vNewKickScatterChange;
	float vKickScatterLerp;
	float vKickScatterFrac;
	int iLastKickScatterDir;
	vec2_t vLastCompensationViewAngles;
	vec2_t vKickCompensation;
	vec2_t vKickCompensationCentering;
	qboolean bManualKickCompensation[2];
	float gunPitch;
	float gunYaw;
	float gunXOfs;
	float gunYOfs;
	float gunZOfs;
	vec3_t vGunOffset;
	vec3_t vGunSpeed;
	vec3_t viewModelOrigin;
	vec3_t viewModelAxis[3];
	vec3_t viewModelAngles;
	int oidTeam;
	int oidPrintTime;
	int oidPrintCharWidth;
	int oidPrintY;
	char oidPrint[1024];
	int oidPrintLines;
	cameraShake_t cameraShake[4];
	float cameraShakePhase;
	float rumbleScale;
	qboolean latchVictorySound;
	int compassLastTime;
	float compassNorthYaw;
	float compassYaw;
	float compassSpeed;
	float compPointerYaw;
	float compPointerSpeed;
	int compassFadeTime;
	int healthFadeTime;
	int ammoFadeTime;
	int stanceFadeTime;
	int offhandFadeTime;
	int offhandFlashTime;
	compassactor_t compassActors[64];
	struct shellshock_t shellshock;
	struct { int time; int duration; } testShock;
	int holdBreathTime;
	int holdBreathInTime;
	int holdBreathDelay;
	float holdBreathFrac;
	qboolean adsViewErrorDone;
	qboolean inKillCam;
	struct bgs_s bgs;
	struct MarkPoly activeMarkPolys;
};

struct GfxMarkFragment
{
	Material *markMaterial;
	unsigned short lmapIndex;
	byte pointCount;
	int firstPoint;
};

struct itemInfo_t
{
	qboolean registered;
	struct XModel *models[2];
	Material *icons[4];
	snd_alias_list_t *pickupSound;
	snd_alias_list_t *ammoPickupSound;
};

typedef void * (*Alloc_t)(int);

struct cg_hudelem_t
{
	float x;
	float y;
	float z;
	float width;
	float height;
	char hudElemLabel[256];
	float labelWidth;
	char hudElemText[256];
	float textWidth;
	Font_s *font;
	float fontScale;
	float fontHeight;
	vec4_t color;
};

struct consoleCommand_t
{
	char *cmd;
	void (*function)();
};

struct lagometer_t
{
	int frameSamples[128];
	int frameCount;
	int snapshotFlags[128];
	int snapshotSamples[128];
	int snapshotCount;
};

struct listColumnInfo_t
{
	listColumnTypes_t type;
	float fWidth;
	const char *pszName;
	int iAlignment;
};

struct sbpicinfo_t
{
	float x;
	float y;
	float w;
	float h;
};

struct cgs_t
{
	struct gameState_t gameState;
	int viewX;
	int viewY;
	int viewWidth;
	int viewHeight;
	float viewAspect;
	int serverCommandSequence;
	int processedSnapshotNum;
	qboolean localServer;
	char gametype[32];
	char szHostName[256];
	int maxclients;
	char mapname[64];
	char redTeam[64];
	char blueTeam[64];
	int voteTime;
	int voteYes;
	int voteNo;
	char voteString[256];
	int teamVoteTime[2];
	int teamVoteYes[2];
	int teamVoteNo[2];
	qboolean teamVoteModified[2];
	char teamVoteString[2][256];
	int levelStartTime;
	int teamScores[2];
	struct XModel *gameModels[256];
	struct EffectTemplate *fxs[64];
	struct EffectTemplate *smokeGrenadeFx;
	shellshock_parms_t shellshockParms[16];
	struct shellshock_parms_t holdBreathParams;
	int numInlineModels;
	struct GfxBrushModel *inlineDrawModel[1023];
	vec3_t inlineModelMidpoints[1023];
	char teamChatMsgs[8][271];
	int teamChatMsgTimes[8];
	int teamChatPos;
	int teamLastChatPos;
	struct cgMedia_t media;
	float compassWidth;
	float compassHeight;
	float compassY;
	clientInfo_t corpseinfo[8];
};

typedef struct weaponInfo_s weaponInfo_t;
struct weaponInfo_s
{
	struct DObj_s *viewModelDObj;
	float viewModelAnimRates[23];
	char handModel[64];
	int iPrevAnim;
	struct XAnimTree_s *tree;
	qboolean registered;
	const gitem_t *item;
	const char *pszTranslatedDisplayName;
	const char *pszTranslatedModename;
	const char *pszTranslatedAIOverlayDescription;
	struct XModel *worldSurfModel;
	struct EffectTemplate *viewFlashEffect;
	struct EffectTemplate *worldFlashEffect;
	vec3_t weaponMidpoint;
	snd_alias_list_t *missileSound;
	snd_alias_list_t *pullbackSound;
	snd_alias_list_t *flashSound;
	snd_alias_list_t *flashSoundPlayer;
	snd_alias_list_t *lastShotSound;
	snd_alias_list_t *lastShotSoundPlayer;
	snd_alias_list_t *meleeSwipeSound;
	snd_alias_list_t *rechamberSound;
	snd_alias_list_t *rechamberSoundPlayer;
	snd_alias_list_t *reloadSound;
	snd_alias_list_t *reloadSoundPlayer;
	snd_alias_list_t *reloadEmptySound;
	snd_alias_list_t *reloadEmptySoundPlayer;
	snd_alias_list_t *reloadStartSound;
	snd_alias_list_t *reloadStartSoundPlayer;
	snd_alias_list_t *reloadEndSound;
	snd_alias_list_t *reloadEndSoundPlayer;
	snd_alias_list_t *raiseSound;
	snd_alias_list_t *altSwitchSound;
	snd_alias_list_t *putawaySound;
	snd_alias_list_t *noteTrackSound[4];
	Material *ammoIcon;
	Material *hHudIcon;
	Material *hModeIcon;
	struct XModel *missileSurfModel;
	void (*missileTrailFunc)();
	float missileDlight;
	vec3_t missileDlightColor;
	int missileRenderfx;
	struct EffectTemplate *shellEjectEffect;
	struct EffectTemplate *lastShotEjectEffect;
	struct EffectTemplate *projExplosionEffect;
	snd_alias_list_t *projExplosionSound;
	struct EffectTemplate *projTrailEffect;
	float trailRadius;
	float wiTrailTime;
	Material *hReticleCenter;
	Material *hReticleSide;
	Material *hADSOverlay;
	vec3_t vPositionOrg[2];
	vec3_t vPositionAng[2];
};

#define FAST_FLOOR(dst, x) { const double bias = 0.5 - 1.0 / (1 << 30); __asm fld x __asm fsub bias __asm fistp dst }

extern ALIGNED(128) cg_t cgArray[1];
extern cg_t * const cg;
extern ALIGNED(128) cgs_t cgsArray[1];
extern cgs_t * const cgs;
extern ALIGNED(128) centity_t cg_entitiesArray[1][1024];
extern centity_t * const cg_entities;
