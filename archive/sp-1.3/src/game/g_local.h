#pragma once

// Tag links, animscripted, entity handlers, gclient_s and level_locals_t

#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "../bgame/bg_actor_prone.h"
#include "game_public.h"
#include "actor_corpse.h"
#include "pathnode.h"
#include "actor_navigation.h"
#include "actor_physics.h"
#include "actor_suppression.h"
#include "actor_threat.h"
#include "actor_events.h"
#include "sentient.h"
#include "g_scr_main.h"
#include "actor.h"
#include "actor_badplace.h"
#include "g_vehicle_path.h"
#include "g_scr_vehicle.h"
#include "g_save.h"

enum fieldtype_t
{
	F_INT = 0,
	F_SHORT = 1,
	F_BYTE = 2,
	F_FLOAT = 3,
	F_STRING = 4,
	F_VECTOR = 5,
	F_ENTITY = 6,
	F_ACTOR = 7,
	F_SENTIENT = 8,
	F_CLIENT = 9,
	F_PATHNODE = 10,
	F_VECTORHACK = 11,
	F_MODEL = 12,
	F_ACTORGROUP = 13
};

struct tagInfo_s
{
	gentity_t *parent;
	gentity_t *next;
	scr_string_t name;
	int index;
	vec3_t axis[4];
	vec3_t parentInvAxis[4];
};

struct animscripted_s
{
	vec3_t axis[4];
	vec3_t originError;
	vec3_t anglesError;
	unsigned short anim;
	unsigned short root;
	byte bStarted;
	byte mode;
	float fHeightOfs;
	float fEndPitch;
	float fEndRoll;
	float fOrientLerp;
};

typedef void (*fn_think)( gentity_t *self );

typedef void (*fn_reached)( gentity_t *pEnt );

typedef void (*fn_blocked)( gentity_t *pSelf, gentity_t *pOther );

typedef void (*fn_touch)( gentity_t *self, gentity_t *other, qboolean bTouched );

typedef void (*fn_use)( gentity_t *pEnt, gentity_t *pOther, gentity_t *pActivator );

typedef void (*fn_pain)( gentity_t *self, gentity_t *pAttacker, int iDamage, const float *vPoint, const int iMod, const float *vDir, int hitLoc );

typedef void (*fn_die)( gentity_t *self, gentity_t *pInflictor, gentity_t *pAttacker, int iDamage, int iMod, int iWeapon, const float *vDir, int hitLoc );

typedef void (*fn_entinfo)( gentity_t *self, float *source );

typedef void (*fn_controller)( const gentity_t *self, int *partBits );

struct entityHandler_t
{
	fn_think think;
	fn_reached reached;
	fn_blocked blocked;
	fn_touch touch;
	fn_use use;
	fn_pain pain;
	fn_die die;
	fn_entinfo entinfo;
	fn_controller controller;
	int methodOfDeath;
	int splashMethodOfDeath;
};

enum clientConnected_t
{
	CON_DISCONNECTED = 0,
	CON_CONNECTING = 1,
	CON_CONNECTED = 2
};

struct clientPersistent_t
{
	clientConnected_t connected;
	usercmd_t cmd;
	usercmd_t oldcmd;
	int maxHealth;
};

struct gclient_s
{
	playerState_t ps;
	clientPersistent_t pers;
	qboolean noclip;
	qboolean ufo;
	qboolean bFrozen;
	int buttons;
	int oldbuttons;
	int latched_buttons;
	int buttonsSinceLastFrame;
	float fGunPitch;
	float fGunYaw;
	float fGunXOfs;
	float fGunYOfs;
	float fGunZOfs;
	int damage_blood;
	vec3_t damage_from;
	qboolean damage_fromWorld;
	int respawnTime;
	float currentAimSpreadScale;
	gentity_t *pHitHitEnt;
	gentity_t *pLookatEnt;
	int iLastFriendlyUseTime;
	bool prevLinkAnglesSet;
	vec4_t prevLinkedInvQuat;
	float linkAnglesFrac;
	bool linkAnglesLocked;
	int inControlTime;
	int lastTouchTime;
	int useHoldEntity;
	int useHoldTime;
	qboolean bDisableAutoPickup;
	int invulnerableExpireTime;
	bool invulnerableActivated;
	bool invulnerableEnabled;
	bool playerMoved;
};

struct trigger_info_t
{
	unsigned short entnum;
	unsigned short otherEntnum;
	int useCount;
	int otherUseCount;
};

enum loading_t
{
	LOADING_DONE = 0,
	LOADING_LEVEL = 1,
	LOADING_SAVEGAME = 2
};

struct level_locals_t
{
	gclient_s *clients;
	gentity_s *gentities;
	int gentitySize;
	int num_entities;
	gentity_s *firstFreeEnt;
	gentity_s *lastFreeEnt;
	sentient_t *sentients;
	actor_t *actors;
	scr_vehicle_t *vehicles;
	TurretInfo *turrets;
	qboolean initializing;
	int maxclients;
	int framenum;
	int time;
	int previousTime;
	int snapTime;
	qboolean newSession;
	int actorCorpseCount;
	SpawnVar spawnVar;
	int reloadDelayTime;
	int absoluteReloadDelayTime;
	int nextObjectiveTime;
	gentity_t *droppedWeaponCue[32];
	qboolean changelevel;
	qboolean bMissionSuccess;
	qboolean bMissionFailed;
	int exitTime;
	qboolean savePersist;
	char cinematic[64];
	float fFogOpaqueDist;
	float fFogOpaqueDistSqrd;
	int iGrenadeHintCount;
	int remapCount;
	int iSearchFrame;
	loading_t loading;
	int actorPredictDepth;
	qboolean bDrawCompassFriendlies;
	qboolean bPlayerIgnoreRadiusDamage;
	qboolean bPlayerIgnoreRadiusDamageLatched;
	int runFrameState;
	unsigned char triggerIndex;
	int currentEntityThink;
	int currentIndex;
	qboolean bRegisterItems;
	int framePos;
	struct {
		int time;
		int entnum;
		scr_string_t name;
		vec3_t tagMat[4];
	} cachedTagMat;
	SoundAlias soundAliasFirst;
	SoundAlias soundAliasLast;
	trigger_info_t pendingTriggerList[256];
	trigger_info_t currentTriggerList[256];
	int pendingTriggerListSize;
	int currentTriggerListSize;
	unsigned char entTriggerIndex[2048];
	byte specialIndex[2048];
	actor_prone_info_t actor_prone_info[96];
	byte tankOnCompass[64];
	byte actorOnCompass[32];
	byte actorTeam[32];
	byte modelMap[256];
	float priorityNodeBias;
};

extern float g_fHitLocDamageMult[19];
extern ALIGNED(128) game_hudelem_t g_hudelems[];
extern qboolean itemRegistered[256];
extern ALIGNED(128) level_locals_t level;
extern ALIGNED(128) gentity_t g_entities[];
extern sentient_t g_sentients[33];
extern char g_nextMap[64];
extern entityHandler_t entityHandlers[26];
extern const char *entityTypeNames[15];
extern const float WEAPON_MAX_RANGE;

extern dvar_t *g_gameskill;
extern dvar_t *g_reloading;
extern dvar_t *g_speed;
extern dvar_t *g_gravity;
extern dvar_t *g_cheats;
extern dvar_t *g_knockback;
extern dvar_t *g_useholdtime;
extern dvar_t *g_debugDamage;
extern dvar_t *g_debugBullets;
extern dvar_t *g_weaponAmmoPools;
extern dvar_t *g_vehicleDrawPath;
extern dvar_t *g_vehicleDebug;
extern dvar_t *g_vehicleTexScrollScale;
extern dvar_t *g_listEntity;
extern dvar_t *g_entinfo;
extern dvar_t *g_entinfo_maxdist;
extern dvar_t *g_entinfo_scale;
extern dvar_t *g_entinfo_AIOnly;
extern dvar_t *g_drawEntBBoxes;
extern dvar_t *g_drawGrenadeHints;
extern dvar_t *g_deathDelay;
extern dvar_t *g_ai;
extern dvar_t *g_spawnai;
extern dvar_t *ai_corpseCount;
extern dvar_t *ai_showNodes;
extern dvar_t *ai_showNodesDist;
extern dvar_t *ai_showNearestNode;
extern dvar_t *ai_showFriendlyChains;
extern dvar_t *ai_showVisData;
extern dvar_t *ai_showVisDataDist;
extern dvar_t *ai_showPaths;
extern dvar_t *ai_showPotentialThreatDir;
extern dvar_t *ai_moveOrientMode;
extern dvar_t *ai_debugFindPath;
extern dvar_t *ai_debugFindPathDirect;
extern dvar_t *ai_debugFindPathWidth;
extern dvar_t *ai_debugFindPathLock;
extern dvar_t *ai_debugAnimDeltas;
extern dvar_t *ai_debugGrenadeFailSafe;
extern dvar_t *ai_debugMayMove;
extern dvar_t *ai_ShowCanshootChecks;
extern dvar_t *ai_debugThreat;
extern dvar_t *ai_debugCoverEntityNum;
extern dvar_t *ai_showBadPlaces;
extern dvar_t *ai_showDodge;
extern dvar_t *ai_noDodge;
extern dvar_t *ai_debugGrenadeHintArc;
extern dvar_t *ai_debugCoverSelection;
extern dvar_t *ai_debugThreatSelection;
extern dvar_t *ai_showRegion;
extern dvar_t *ai_debugCoverNode;
extern dvar_t *ai_showClaimedNode;
extern dvar_t *ai_playerNearAccuracy;
extern dvar_t *ai_playerNearRange;
extern dvar_t *ai_playerFarAccuracy;
extern dvar_t *ai_playerFarRange;
extern dvar_t *ai_badPathSpam;
extern dvar_t *ai_vsPlayerUseAccuGraphOnly;
extern dvar_t *ai_debugEntIndex;
extern dvar_t *player_deathInvulnerableTime;
extern dvar_t *player_deathInvulnerableToMelee;
extern dvar_t *g_player_maxhealth;
extern dvar_t *g_player_deathInvulnerableTime;
extern dvar_t *g_NoScriptSpam;
extern dvar_t *g_connectpaths;
extern dvar_t *g_playerTrailTime;
extern dvar_t *g_dumpAnims;
extern dvar_t *g_dumpAnimsCommands;
extern dvar_t *ai_disableSpawn;
extern dvar_t *g_accuracyStanceProneMod;
extern dvar_t *g_accuracyStanceCrouchMod;
extern dvar_t *g_changelevel_time;
extern dvar_t *g_debugLocDamage;
extern dvar_t *g_friendlyNameDist;
extern dvar_t *g_friendlyfireDist;
extern dvar_t *g_friendlyfireUseDist;
extern dvar_t *g_friendlyfireUseTime;
extern dvar_t *player_meleeRange;
extern dvar_t *player_meleeWidth;
extern dvar_t *player_meleeHeight;
extern dvar_t *g_earthquakeEnable;

// scr_const.cpp
void GScr_LoadConsts();

// sentient.h
inline team_t Sentient_EnemyTeam(team_t eTeam)
{
	const team_t _EnemyTeam[] = { TEAM_FREE, TEAM_ALLIES, TEAM_AXIS, TEAM_FREE, TEAM_FREE };

	return _EnemyTeam[eTeam];
}

// player_use.cpp
void Player_UpdateActivate(gentity_t *ent);
void Player_CheckFriendlyFireUse(playerState_t *ps);
void Player_UpdateCursorHints(gentity_t *ent);
void Player_UpdateLookAtEntity(gentity_t *ent);

// g_main.cpp
void G_FreeEntities();
void G_ClearLowHunk();
void G_SetNextMap(const char *mapname);
void G_CheckReloadStatus();
void G_RunThink(gentity_t *ent);
void G_XAnimUpdateEnt(gentity_t *ent);
void G_LocationalTrace(trace_t *results, const float *start, const float *end, int passEntityNum, int contentmask, unsigned char *priorityMap);
int G_LocationalTracePassed(const float *start, const float *end, int passEntityNum, int contentmask);
void G_SightTrace(int *hitNum, const float *start, const float *end, int passEntityNum, int contentmask);
void G_AddDebugString(const float *xyz, const float *color, float scale, const char *pszText);
void G_DrawEntityBBoxes();
void ShowEntityInfo();

// g_mover.cpp
void use_trigger_use(gentity_t *pSelf, gentity_t *pEnt, gentity_t *pOther);
void trigger_use(gentity_t *self);
void trigger_use_touch(gentity_t *self);
qboolean G_TryPushingEntity( gentity_t *check, gentity_t *pusher, vec3_t move, vec3_t amove );
void G_MoverTeam(gentity_t *ent);
void G_RunMover(gentity_t *ent);

// g_weapon.cpp
qboolean LogAccuracyHit(gentity_t *target, gentity_t *attacker);
void G_SetEquippedOffHand(int clientNum, int offHandIndex);
void G_SelectWeaponIndex(int clientNum, int iWeaponIndex);
void Weapon_RocketLauncher_Fire(gentity_t *ent, float spread, weaponParms *targetOffset);
gentity_t *weapon_grenadelauncher_fire(gentity_t *ent, int grenType, weaponParms *wp);
void G_UseOffHand(gentity_t *ent);
void Weapon_Melee(gentity_t *ent, weaponParms *wp, float range, float width, float height);
void FireWeaponMelee(gentity_t *ent);
void Bullet_Fire_Extended(int sourceEntityNum, gentity_t *attacker, float *start, const float *end, float damageMultiplier, int recursion, const weaponParms *wp, int weaponEntityNum);
void G_SetupWeaponDef();
void Bullet_Endpos( float spread, float *end, const weaponParms *wp, float maxRange );
void Bullet_Fire(gentity_t *attacker, float spread, weaponParms *wp, const gentity_t *weaponEnt);
void FireWeapon(gentity_t *ent);
int G_GivePlayerWeapon(playerState_s *ps, int weapon);

// g_combat.cpp
void G_ParseHitLocDmgTable();
void TossClientItems(gentity_t *self);
scr_string_t G_GetHitLocationString(int hitLoc);
qboolean G_CanRadiusDamageFromPos(gentity_t *targ, const float *targetPos, const float *centerPos, float radius, unsigned char useEyeOffset);
void G_Damage(gentity_t *targ, gentity_t *inflictor, gentity_t *attacker, const float *dir, const float *point, int damage, int dflags, int mod, int hitLoc);
qboolean G_RadiusDamage(const float *origin, gentity_t *attacker, float fInnerDamage, float fOuterDamage, float radius, gentity_t *ignore, int mod);
void player_die(gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath, int iWeapon, const float *vDir, int hitLoc);

// g_utils.cpp
int G_FindConfigstringIndex(const char *name, int start, int max, int create, const char *errormsg);
int G_LocalizedStringIndex(const char *string);
int G_MaterialIndex(const char *name);
const char* G_ModelName(int modelIndex);
int G_EffectIndex(const char *name);
int G_ShellShockIndex(const char *name);
SoundAlias G_SoundAliasIndexPermanent(const char *name);
XAnimTree_s *G_GetEntAnimTree(gentity_t *ent);
qboolean G_EntIsLinkedTo(gentity_t *ent, gentity_t *parent);
int G_DObjUpdateServerTime(gentity_t *ent, int bNotify);
void G_DObjCalcBone(gentity_t *ent, int boneIndex);
DObjAnimMat *G_DObjGetLocalBoneIndexMatrix(const gentity_t *ent, int boneIndex);
gentity_t *G_Find(gentity_t *from, int fieldofs, unsigned short match);
int G_rand();
void G_InitGentity(gentity_t *e);
void G_PrintEntities();
void G_FreeEntityRefs(gentity_t *ed);
void G_FreeEntityDelay(gentity_t *ent);
void G_AddEvent( gentity_t *ent, int event, int eventParm );
void G_SetConstString(unsigned short *to, const char *from);
const char *G_GetEntityTypeName(gentity_t *ent);
void G_srand(unsigned int seed);
unsigned int G_GetRandomSeed();
void G_SetAngle( gentity_t *ent, const vec3_t angle );
SoundAlias G_SoundAliasIndexTransient(const char *name);
int G_XModelBad(int index);
float G_flrand(float min, float max);
int G_irand(int min, int max);
float G_random();
void G_SetOrigin( gentity_t *ent, const vec3_t origin );
float G_crandom();
void G_PlaySoundAliasWithNotify(gentity_t *ent, unsigned short index, unsigned int notifyString, qboolean stoppable, int event, int notifyevent);
void G_OverrideModel(int modelindex, const char *defaultModelName);
void G_CalcTagParentAxis(gentity_t *ent, vec3_t *parentAxis);
void G_SetFixedLink(gentity_t *ent, int eAngles);
void G_CalcTagAxis(gentity_t *ent, qboolean bAnglesOnly);
void G_CalcTagParentRelAxis(gentity_t *ent, vec3_t *parentRelAxis);
void G_SetPlayerFixedLink(gentity_t *ent);
void G_GeneralLink(gentity_t *ent);
int G_ModelIndex( const char *name );
void G_SetModel(gentity_t *ent, const char *modelName);
void G_EntUnlink(gentity_t *ent);
int G_EntLinkToWithOffset(gentity_t *ent, gentity_t *parent, unsigned int tagName, const float *originOffset, const float *anglesOffset);
int G_EntLinkTo(gentity_t *ent, gentity_t *parent, unsigned int tagName);
gentity_s* G_Spawn(void);
gentity_s* G_TempEntity(const vec3_t origin, int event);
void G_DObjUpdate(gentity_t *ent);
void G_EntDetachAll(gentity_t *ent);
int G_EntDetach(gentity_t *ent, const char *modelName, unsigned int tagName);
int G_EntAttach(gentity_t *ent, const char *modelName, unsigned int tagName, int ignoreCollision);
void G_PlaySoundAlias(gentity_t *ent, unsigned short index);
void G_FreeEntity(gentity_t *ent);
void G_DObjGetWorldBoneIndexMatrix(const gentity_t *ent, int boneIndex, vec3_t *tagMat);
int G_DObjGetWorldTagMatrix(const gentity_t *ent, unsigned int tagName, float tagMat[4][3]);
void G_DObjGetWorldBoneIndexPos(const gentity_t *ent, int boneIndex, float *pos);
DObjAnimMat* G_DObjGetLocalTagMatrix(const gentity_t *ent, unsigned int tagName);
int G_DObjGetWorldTagPos(const gentity_t *ent, unsigned int tagName, float *pos);

// g_svcmds.cpp
void Svcmd_EntityList_f();

// g_hudelem.cpp
void Scr_GetHudElemField(int entnum, int offset);
void Scr_SetHudElemField(int entnum, int offset);
void Scr_FreeHudElemConstStrings(game_hudelem_s *hud);
void GScr_AddFieldsForHudElems();
BuiltinMethod HudElem_GetMethod(const char **pName);
void HudElem_UpdateClient(gclient_t *client);
void HudElem_DestroyAll();
void GScr_NewHudElem();

// g_spawn.cpp
int G_SpawnString(const char *key, const char *defaultString, const char **out);
void G_DuplicateEntityFields(gentity_t *dest, const gentity_t *source);
void G_DuplicateScriptFields(gentity_t *dest, const gentity_t *source);
int G_CallSpawnEntity(gentity_t *ent);
void GScr_AddFieldsForEntity();
void GScr_AddFieldsForRadiant();
void Scr_FreeEntity(gentity_t *ent);
void Scr_AddEntity(gentity_t *ent);
gentity_t* Scr_GetEntity(unsigned int index);
void Scr_FreeHudElem(game_hudelem_s *hud);
void Scr_AddHudElem(game_hudelem_t *hud);
scr_thread_t Scr_ExecEntThread(gentity_t *ent, int handle, unsigned int paramcount);
void Scr_Notify(gentity_t *ent, unsigned short stringValue, unsigned int paramcount);
void Scr_GetEntityField(int entnum, int offset);
void Scr_GetEnt();
void Scr_GetEntArray();
int G_SpawnFloat(const char *key, const char *defaultString, float *out);
int G_SpawnInt(const char *key, const char *defaultString, int *out);
int G_SpawnVector(const char *key, const char *defaultString, float *out);
void SP_worldspawn();
void G_LoadStructs();
void G_CallSpawn(void);
void G_SpawnEntitiesFromString();

// g_client.cpp
void UpdateClientDeltaAngles(gclient_t *client);
void G_GetPlayerViewDirection(const gentity_t *ent, float *forward, float *right, float *up);
void respawn(gentity_t *ent);
void HeadHitEnt_Pain(gentity_t *pSelf, gentity_t *pAttacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc);
void G_RemoveHeadHitEnt(gentity_t *pSelf);
void SetClientOrigin(gentity_t *ent, const float *origin);
void G_GetPlayerViewOrigin(const gentity_t *ent, float *origin);
qboolean SpotWouldTelefrag(gentity_t *spot);
void G_FinishSetupSpawnPoint(gentity_t *ent);
void SP_info_player_start(gentity_t *ent);
void Client_Touch(gentity_t *pSelf, gentity_t *pOther, qboolean bTouched);
void SetClientViewAngle(gentity_t *ent, const float *angle);
void HeadHitEnt_Die(gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath, int iWeapon, const float *vDir, int hitLoc);
void G_UpdateHeadHitEnt(gentity_t *pSelf);
gentity_t *SelectRandomDeathmatchSpawnPoint();
gentity_t *SelectSpawnPoint(const float *avoidPoint, float *origin, float *angles);
gentity_t *SelectInitialSpawnPoint(float *origin, float *angles);
void ClientSpawn(gentity_t *ent);
void ClientBegin(int clientNum);

// g_items.cpp
void G_GetItemClassname(const gitem_s *item, unsigned short *out);
void ClearRegisteredItems();
void SaveRegisteredItems();
void RegisterItem( int iItemIndex, qboolean bUpdateCS );
void G_RegisterWeapon(int weapIndex);
int IsItemRegistered(int iItemIndex);
void FinishSpawningItem(gentity_t *ent);
void G_RunItem(gentity_t *ent);
int Add_Ammo(gentity_t *pSelf, int weapon, int count, int fillClip);
gentity_s* Drop_Item(gentity_t *ent, const gitem_s *item, float angle, int novelocity);
gentity_s* Drop_Weapon(gentity_t *entity, int weapon, unsigned int tag);
void Touch_Item(gentity_t *ent, gentity_t *other, int touched);
void Touch_Item_Auto(gentity_t *ent, gentity_t *other, int touched);
void G_SpawnItem(gentity_t *ent, const gitem_s *item);

// g_cmds.cpp
void G_setfog(const char *fogstring);
void Cmd_SetSoundLength_f();
void Cmd_MenuResponse_f(gentity_t *pEnt);
void Cmd_SetViewpos_f(gentity_t *ent);
void Cmd_Give_f(gentity_t *ent);
void Cmd_Take_f(gentity_t *ent);

// g_active.cpp
void G_TouchEnts(gentity_t *ent, int numtouch, int *touchents);
gentity_t *G_GetPlayer();
void G_UpdatePlayer(gentity_t *ent);
void G_DoTouchTriggers(gentity_t *ent);
void G_UpdatePlayerTriggers(gentity_t *ent);
void ClientEvents(gentity_t *ent, int oldEventSequence);
void ClientThink_real(gentity_t *ent);
void ClientEndFrame(gentity_t *entity);

// turret.cpp
void G_InitTurrets();
void turret_SetDefaultDropPitch(gentity_t *self, float pitch);
void turret_controller(const gentity_t *self, int *partBits);
void SP_turret_XAnimPrecache(ScriptFunctions *functions, const char *classname);
void G_DeactivateTurret(gentity_t *self);
qboolean turret_CanTargetPoint(const gentity_t *self, const float *vPoint, float *vSource, float *localAngles);
qboolean turret_CanTargetSentient(const gentity_t *self, const sentient_t *sentient, float *targetPosition, float *muzzlePosition, float *localAngles);
qboolean G_IsTurretUsable(gentity_t *useEnt, gentity_t *playerEnt);
void turret_use(gentity_t *self, gentity_t *owner, gentity_t *other);
void G_SpawnTurret(gentity_t *ent, const char *weaponName);
void SP_turret(gentity_t *ent);
void turret_RestoreDefaultDropPitch(gentity_t *self);
void turret_think_init(gentity_t *ent);
qboolean turret_IsFiring(gentity_t *self);
void turret_shoot(gentity_t *self);
qboolean turret_canuse(actor_t *actor, gentity_t *pTurret);
void turret_ClearTargetEnt(gentity_t *self);
void G_ClientStopUsingTurret(gentity_t *self);
void turret_think_client(gentity_t *self);
void G_FreeTurret(gentity_t *ent);
void turret_think(gentity_t *self);

// g_trigger.cpp
void G_Trigger(gentity_t *self, gentity_t *other);
void hurt_use(gentity_t *self, gentity_t *ent, gentity_t *other);
void SP_trigger_lookat(gentity_t *ent);
void SP_trigger_hurt(gentity_t *self);
void SP_trigger_damage(gentity_t *ent);
void SP_trigger_multiple(gentity_t *self);
void SP_trigger_radius(gentity_t *ent);
void SP_trigger_disk(gentity_t *ent);
void SP_trigger_friendlychain(gentity_t *ent);
void SP_trigger_once(gentity_t *ent);
void Touch_Multi(gentity_t *self, gentity_t *other, int touched);
void Touch_FriendlyChain(gentity_t *self, gentity_t *other, qboolean bTouched);
void hurt_touch(gentity_t *self, gentity_t *other, int touched);
void Activate_trigger_damage(gentity_t *pEnt, gentity_t *pOther, int iDamage, int iMOD);
void G_GrenadeTouchTriggerDamage( gentity_t *pActivator, const vec3_t vStart, const vec3_t vEnd, int iDamage, int iMOD );
void G_CheckHitTriggerDamage( gentity_t *pActivator, const vec3_t vStart, const vec3_t vEnd, int iDamage, int iMOD );
void Die_trigger_damage(gentity_t *pSelf, gentity_t *pInflictor, gentity_t *pAttacker, int iDamage, int iMod, int iWeapon, const float *vDir, int hitLoc);
void Pain_trigger_damage(gentity_t *pSelf, gentity_t *pAttacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc);
void Use_trigger_damage(gentity_t *pEnt, gentity_t *pOther, gentity_t *pActivator);

// g_missile.cpp
void G_ExplodeMissile(gentity_t *ent);
gentity_s* fire_grenade(gentity_t *parent, float *start, float *dir, int grenadeWPID, int time);
gentity_s* fire_rocket(gentity_t *parent, float *start, float *dir);
void G_MissileTrace(trace_t *results, const float *start, const float *end, int passEntityNum, int contentmask);
void G_RunMissile(gentity_t *ent);
int G_PredictMissile(gentity_t *ent, int duration, float *vLandPos, qboolean allowBounce, int *timeAtRest);

// g_actor_prone.cpp
void G_InitActorProneInfo(actor_t *actor);
void G_ActorEnterProne(actor_t *actor, int iTransTime);
void G_ActorExitProne(actor_t *actor, int iTransTime);

// g_misc.cpp
float G_GetEntInfoScale();
void SP_info_null(gentity_t *self);
void SP_info_notnull(gentity_t *self);
void SP_info_notnull_big(gentity_t *self);
void SP_light(gentity_t *self);
void SP_info_volume(gentity_t *self);
void TeleportPlayer(gentity_t *player, float *origin, float *angles);
void SP_sound_blend(gentity_t *self);
void G_SetSoundBlend(gentity_t *ent, unsigned short alias0, unsigned short alias1, float lerp);
void SP_corona(gentity_t *ent);
gentity_t *G_SpawnSoundBlend();
void misc_EntInfo(gentity_t *self, float *source);

// g_debug.cpp
void G_DebugArc(const float *center, float radius, float angle0, float angle1, const float *color, qboolean depthTest, int duration);
void G_DebugCircleEx(const float *center, float radius, const float *dir, const float *color, qboolean depthTest, int duration);
void G_DebugCircle(const float *center, float radius, const float *color, qboolean depthTest, qboolean onGround, int duration);

// g_animscripted.cpp
void G_ReduceOriginError(float *origin, float *originError, float frametime);
void G_ReduceAnglesError(float *angles, float *anglesError, float frametime, float angleLerpRate);
void GScr_GetStartAngles();
void GScr_GetCycleOriginOffset();
void G_Animscripted_Think(gentity_t *ent);
void GScr_GetStartOrigin();
void G_Animscripted(gentity_t *ent, const float *origin, const float *angles, unsigned int anim, unsigned int root, unsigned int notifyName, unsigned char animMode);

// g_scr_mover.cpp
void ScriptEntCmdGetCommandTimes(float *pfTotalTime, float *pfAccelTime, float *pfDecelTime);
void ScriptEntCmd_SetCanDamage(scr_entref_t entref);
void ScriptEntCmd_Solid(scr_entref_t entRef);
void ScriptEntCmd_NotSolid(scr_entref_t entRef);
BuiltinMethod ScriptEnt_GetMethod(const char **pName);
void InitScriptMover(gentity_t *pSelf);
void SP_script_origin(gentity_t *ent);
void SP_script_model(gentity_t *ent);
void SP_script_brushmodel(gentity_t *ent);
void ScriptEntCmd_GravityMove(scr_entref_t entRef);
void ScriptEntCmd_RotateVelocity(scr_entref_t entref);
void Reached_ScriptMover(gentity_t *pEnt);
void ScriptEntCmd_Vibrate(scr_entref_t entref);
void ScriptEnt_RotateAxis(scr_entref_t entref, int iAxis);
void ScriptEntCmd_RotateRoll(scr_entref_t entref);
void ScriptEntCmd_RotateYaw(scr_entref_t entref);
void ScriptEntCmd_RotatePitch(scr_entref_t entref);
void ScriptEnt_MoveAxis(scr_entref_t entref, int iAxis);
void ScriptEntCmd_MoveZ(scr_entref_t entref);
void ScriptEntCmd_MoveY(scr_entref_t entref);
void ScriptEntCmd_MoveX(scr_entref_t entref);
void ScriptEntCmd_RotateTo(scr_entref_t entref);
void ScriptEntCmd_MoveTo(scr_entref_t entref);

// g_client_script_cmd.cpp
void PlayerCmd_takeWeapon(scr_entref_t entref);
void PlayerCmd_takeAllWeapons(scr_entref_t entref);
void PlayerCmd_getCurrentWeapon(scr_entref_t entref);
void PlayerCmd_getCurrentOffhand(scr_entref_t entRef);
void PlayerCmd_getFractionMaxAmmo(scr_entref_t entRef);
void PlayerCmd_getNormalizedMovement(scr_entref_t entref);
void PlayerCmd_useButtonPressed(scr_entref_t entref);
void PlayerCmd_attackButtonPressed(scr_entref_t entref);
void PlayerCmd_meleeButtonPressed(scr_entref_t entref);
void PlayerCmd_buttonPressed(scr_entref_t entref);
void PlayerCmd_playerADS(scr_entref_t entref);
void PlayerCmd_isOnGround(scr_entref_t entref);
void PlayerCmd_AllowStand(scr_entref_t entref);
void PlayerCmd_AllowCrouch(scr_entref_t entref);
void PlayerCmd_AllowProne(scr_entref_t entref);
void PlayerCmd_AllowLeanLeft(scr_entref_t entref);
void PlayerCmd_AllowLeanRight(scr_entref_t entref);
BuiltinMethod Player_GetMethod(const char **pName);
void PlayerCmd_giveWeapon(scr_entref_t entRef);
void PlayerCmd_hasWeapon(scr_entref_t entref);
void PlayerCmd_switchToWeapon(scr_entref_t entRef);
void PlayerCmd_switchToOffhand(scr_entref_t entref);
void PlayerCmd_giveStartAmmo(scr_entref_t entref);
void PlayerCmd_giveMaxAmmo(scr_entref_t entRef);
void PlayerCmd_getFractionStartAmmo(scr_entref_t entRef);

// g_load_utils.cpp
int G_SpawnStringInternal(const SpawnVar *spawnVar, const char *key, const char *defaultString, const char **out);
const char *vtos( const vec3_t v );
int G_ParseSpawnVars(SpawnVar *spawnVar);

// g_scr_load_obj.cpp
void GScr_LoadEntities();
void GScr_LoadScripts(const char *mapname, ScriptFunctions *functions);

// g_client_fields.cpp
void GScr_AddFieldsForClient();
void Scr_SetClientField(gclient_s *client, int offset);
void Scr_GetClientField(gclient_s *client, int offset);
