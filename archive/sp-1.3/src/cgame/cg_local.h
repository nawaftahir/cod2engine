#pragma once

#include "../qcommon/qcommon.h"
#include "../bgame/bg_public.h"
#include "../xanim/xanim_public.h"
#include "../renderer/tr_public.h"
#include "../universal/com_sndalias.h"
#include "../snd_local.h"
#include "../ui/ui_shared.h"
#include "cg_public.h"
#include "../stringed/stringed_public.h"

enum BlurPriority
{
	BLUR_PRIORITY_NONE = 0,
	BLUR_PRIORITY_SCRIPT = 1,
	BLUR_PRIORITY_CODE = 2
};

enum BlurTime
{
	BLUR_TIME_RELATIVE = 0,
	BLUR_TIME_ABSOLUTE = 1
};

enum InvalidCmdHintType
{
	INVALID_CMD_NONE = 0,
	INVALID_CMD_NO_AMMO_BULLETS = 1,
	INVALID_CMD_NO_AMMO_FRAG_GRENADE = 2,
	INVALID_CMD_NO_AMMO_SMOKE_GRENADE = 3,
	INVALID_CMD_STAND_BLOCKED = 4,
	INVALID_CMD_CROUCH_BLOCKED = 5
};

enum leType_t
{
	LE_MOVING_TRACER = 0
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
	vec3_t normal;
	union GfxColor color;
	vec2_t texCoord;
	vec2_t lmapCoord;
	vec3_t binormal;
	vec3_t tangent;
};

struct MarkPoly
{
	struct MarkPoly *prevMark;
	struct MarkPoly *nextMark;
	int lastFrameDrawn;
	vec3_t origin;
	float radius;
	Material *mtlHandle;
	short unsigned int lmapIndex;
	byte vertCount;
	GfxWorldVertex verts[9];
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
	Material *friendlyFireMaterial;
	Material *tracerMaterial;
	Material *hintMaterials[133];
	Material *stanceMaterials[4];
	Material *objectiveMaterials[2];
	Material *damageMaterial;
	Material *mantleHint;
	Font_s *smallDevFont;
	Font_s *bigDevFont;
	snd_alias_list_t *noAmmoSound;
	snd_alias_list_t *landDmgSound;
	snd_alias_list_t *potatoBounceSound[23];
	snd_alias_list_t *grenadeBounceSound[23];
	snd_alias_list_t *grenadeExplodeSound[23];
	snd_alias_list_t *rocketExplodeSound[23];
	snd_alias_list_t *bulletHitSmallSound[23];
	snd_alias_list_t *bulletHitLargeSound[23];
	snd_alias_list_t *bulletHitAPSound[23];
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
	Material *checkbox_active;
	Material *checkbox_current;
	Material *checkbox_done;
	Material *checkbox_fail;
	Material *objective_backdrop;
	Material *compassping_friendlyfiring;
	Material *compassping_friendlyyelling;
	Material *compassping_enemyfiring;
	Material *compassping_enemyyelling;
	Material *compassping_grenade;
	Material *compassping_explosion;
	Material *grenadeIcon;
	Material *grenadePointer;
	struct FxImpactTable *fx;
	struct EffectTemplate *fxNoBloodFleshHit;
};

struct compassactor_t
{
	int lastUpdate;
	vec2_t lastPos;
	float lastYaw;
	int beginFadeTime;
	byte enemy;
};

struct playerEntity_t
{
	float fLastWeaponPosFrac;
	qboolean bPositionToADS;
	float fOOPositionBlendTime;
	vec3_t vPositionBlendOrg;
	vec3_t vPositionBlendAng;
	vec3_t vPositionLastOrg;
	vec3_t vPositionLastAng;
	float fLastIdleFactor;
	vec3_t vLastMoveOrg;
	vec3_t vLastMoveAng;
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

struct CEntActorInfo
{
	int proneType;
	float pitch;
	float roll;
	float height;
};

struct CEntTurretInfo
{
	float pitch;
	float yaw;
	float barrelPitch;
};

struct CEntVehicleInfo
{
	float pitch;
	float yaw;
	float roll;
	float barrelPitch;
	float steerYaw;
	float time;
};

struct CEntLoopFx
{
	int dl_time;
};

struct centity_s
{
	entityState_t currentState;
	entityState_t nextState;
	byte nextValid;
	byte cullIn;
	byte bMuzzleFlash;
	byte bTrailMade;
	int previousEventSequence;
	vec3_t lerpOrigin;
	vec3_t lerpAngles;
	vec3_t lightingOrigin;
	union {
		struct CEntActorInfo actor;
		struct CEntTurretInfo turret;
		struct CEntVehicleInfo vehicle;
		struct CEntLoopFx loopFx;
	};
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

struct compasstank_t
{
	int lastUpdate;
	vec2_t lastPos;
	float lastYaw;
};

struct objectiveInfo_t
{
	objectiveState_t state;
	vec3_t origin[8];
	char string[1024];
	int ringTime;
	int ringToggle;
	int icon;
};

struct cg_t
{
	int clientFrame;
	int clientNum;
	DemoType demoType;
	CubemapShot cubemapShot;
	int cubemapSize;
	int serverCommandSequence;
	int latestSnapshotNum;
	int latestSnapshotTime;
	qboolean loaded;
	struct snapshot_t *snap;
	struct snapshot_t *nextSnap;
	struct snapshot_t activeSnapshots[2];
	qboolean createdNextSnap;
	float frameInterpolation;
	int frametime;
	int animFrametime;
	int time;
	int oldTime;
	int physicsTime;
	playerState_t predictedPlayerState;
	centity_t predictedPlayerEntity;
	struct playerEntity_t playerEntity;
	qboolean validPPS;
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
	qboolean zoomed;
	int zoomTime;
	float zoomSensitivity;
	float zoomval;
	int vehicleInitView;
	vec3_t prevVehicleInvAxis[3];
	int scoresRequestTime;
	qboolean showScores;
	int scoreFadeTime;
	qboolean showItems;
	int itemFadeTime;
	int centerPrintTime;
	int centerPrintCharWidth;
	char centerPrint[1024];
	int centerPrintLines;
	int fadeTime;
	float fadeRate;
	vec4_t fadeColor1;
	vec4_t fadeColor2;
	BlurPriority blurPriority;
	BlurTime blurTime;
	int blurTimeStart;
	int blurTimeEnd;
	float blurStart;
	float blurEnd;
	float blurRadius;
	int timeScaleTimeStart;
	int timeScaleTimeEnd;
	float timeScaleStart;
	float timeScaleEnd;
	int deadquoteStartTime;
	int crosshairClientNum;
	int crosshairClientTime;
	int crosshairPowerupNum;
	int crosshairPowerupTime;
	int cursorHintIcon;
	int cursorHintTime;
	int cursorHintFade;
	int cursorHintString;
	int lastClipFlashTime;
	InvalidCmdHintType invalidCmdHintType;
	int invalidCmdHintTime;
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
	struct viewDamage_t viewDamage[8];
	int damageTime;
	float damageX;
	float damageY;
	float damageValue;
	int weapIdleTime;
	qboolean nomarks;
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
	vec2_t vKickScatter;
	vec2_t vNewKickScatterChange;
	float vKickScatterLerp;
	float vKickScatterFrac;
	int iLastKickScatterDir;
	vec2_t vLastCompensationViewAngles;
	vec2_t vKickCompensation;
	vec2_t vKickCompensationCentering;
	qboolean bManualKickCompensation[2];
	byte isSaving;
	float gunPitch;
	float gunYaw;
	float gunXOfs;
	float gunYOfs;
	float gunZOfs;
	vec3_t vGunOffset;
	vec3_t vGunSpeed;
	vec3_t vAngOfs;
	vec3_t viewModelOrigin;
	vec3_t viewModelAxis[3];
	vec3_t viewModelAngles;
	struct cameraShake_t cameraShake[4];
	float cameraShakePhase;
	float rumbleScale;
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
	float scrFadeAlpha;
	float scrFadeAlphaCurrent;
	int scrFadeStartTime;
	int scrFadeDuration;
	byte linked;
	vec3_t prevLinkedInvAxis[3];
	struct compassactor_t compassActors[32];
	struct compasstank_t compassTanks[64];
	struct objectiveInfo_t objectives[16];
	struct shellshock_t shellshock;
	struct {
		int time;
		int duration;
	} testShock;
	int holdBreathTime;
	int holdBreathInTime;
	int holdBreathDelay;
	float holdBreathFrac;
	int bloodLastTime;
	struct MarkPoly activeMarkPolys;
};

struct GfxMarkFragment
{
	Material *markMaterial;
	short unsigned int lmapIndex;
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

struct cg_hudelem_t
{
	float x;
	float y;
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

struct cgs_t
{
	int viewX;
	int viewY;
	int viewWidth;
	int viewHeight;
	float viewAspect;
	int maxclients;
	char mapname[64];
	byte started;
	struct EffectTemplate *fxs[64];
	struct shellshock_parms_t shellshockParms[16];
	struct shellshock_parms_t holdBreathParams;
	int numInlineModels;
	struct GfxBrushModel *inlineDrawModel[1023];
	vec3_t inlineModelMidpoints[1023];
	struct cgMedia_t media;
	float compassWidth;
	float compassHeight;
};

typedef struct weaponInfo_s weaponInfo_t;
struct weaponInfo_s
{
	struct DObj_s *viewModelDObj;
	float viewModelAnimRates[23];
	char handModel[64];
	int iPrevAnim;
	qboolean hasAnimTree;
	struct XAnimTree_s *tree;
	qboolean registered;
	const gitem_t *item;
	const char *translatedDisplayName;
	const char *translatedModename;
	const char *translatedAIOverlayDescription;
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

extern ALIGNED(128) cg_t cgArray[1];
extern cg_t *const cg;
extern ALIGNED(128) cgs_t cgsArray[1];
extern cgs_t *const cgs;
extern ALIGNED(128) centity_t cg_entitiesArray[1][2048];
extern centity_t *const cg_entities;

void CG_SetShadowHintForRefEntity_Internal(int shadowHintBits, GfxEntity *ent);

inline void CG_SetShadowHintForRefEntity(int eFlags, GfxEntity *ent)
{
	int shadowHintBits = eFlags & 0xE000;

	if (shadowHintBits)
		CG_SetShadowHintForRefEntity_Internal(shadowHintBits, ent);
}

void CG_ImpactMark(Material *markMaterial, const vec_t *origin, const vec_t *dir, float orientation, const vec_t *color, float radius);
