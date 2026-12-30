#pragma once

// Turret, entity kinds and gentity_s

struct TurretInfo
{
	bool inuse;
	int state;
	int flags;
	int fireTime;
	gentity_t *manualTarget;
	gentity_t *target;
	vec3_t targetPos;
	int targetTime;
	vec3_t missOffsetNormalized;
	float arcmin[2];
	float arcmax[2];
	float initialYawmin;
	float initialYawmax;
	float dropPitch;
	int convergenceTime[2];
	int suppressTime;
	float maxRangeSquared;
	sentient_t *detachSentient;
	int stance;
	int prevStance;
	int fireSndDelay;
	float accuracy;
	vec3_t userOrigin;
	int prevSentTarget;
	float aiSpread;
	float playerSpread;
	team_t eTeam;
	vec3_t originError;
	vec3_t anglesError;
	float pitchCap;
	SoundAlias fireSnd;
	SoundAlias fireSndPlayer;
	SoundAlias stopSnd;
	SoundAlias stopSndPlayer;
};

struct item_ent_t
{
	int clipAmmoCount;
	unsigned short index;
};

struct spawner_ent_t
{
	int team;
	int timestamp;
};

struct trigger_ent_t
{
	int threshold;
	int accumulate;
	int timestamp;
};

struct mover_ent_t
{
	float decelTime;
	float aDecelTime;
	float speed;
	float aSpeed;
	float midTime;
	float aMidTime;
	vec3_t pos1;
	vec3_t pos2;
	vec3_t pos3;
	vec3_t apos1;
	vec3_t apos2;
	vec3_t apos3;
};

struct grenade_ent_t
{
	vec3_t predictLandPos;
	int predictLandTime;
	int timestamp;
	float time;
};

struct gentity_s
{
	entityState_t s;
	entityShared_t r;
	gclient_t *client;
	actor_t *actor;
	sentient_t *sentient;
	scr_vehicle_t *scr_vehicle;
	TurretInfo *pTurretInfo;
	byte physicsObject;
	byte takedamage;
	byte active;
	byte nopickup;
	byte model;
	byte attachIgnoreCollision;
	byte handler;
	scr_string_t classname;
	scr_string_t script_linkName;
	scr_string_t script_noteworthy;
	scr_string_t target;
	scr_string_t targetname;
	int spawnflags;
	int flags;
	int clipmask;
	int processedFrame;
	gentity_t *parent;
	int nextthink;
	int health;
	int maxHealth;
	int dmg;
	int count;
	gentity_t *chain;
	gentity_t *activator;
	union {
		item_ent_t item;
		spawner_ent_t spawner;
		trigger_ent_t trigger;
		mover_ent_t mover;
		grenade_ent_t grenade;
	};
	scr_string_t lookAtText0;
	scr_string_t lookAtText1;
	struct {
		scr_string_t notifyString;
		SoundAlias index;
		byte stoppable;
		int basetime;
		int duration;
	} snd_wait;
	tagInfo_t *tagInfo;
	gentity_t *tagChildren;
	animscripted_t *scripted;
	byte attachModelNames[7];
	scr_string_t attachTagNames[7];
	unsigned short disconnectedLinks;
	int iDisconnectTime;
	float angleLerpRate;
	XAnimTree_s *pAnimTree;
	gentity_t *nextFree;
};

// game functions that client, server and script call
// g_main.cpp
int G_GetTime();
qboolean G_DemoPlaying();
void G_InitGame(int randomSeed, qboolean restart, int checksum, qboolean loadScripts, qboolean savegame, SaveGame **save);
bool G_IsNextMapWaiting();
void G_LoadNextMap();
void G_CheckLoadGame(int checksum, SaveGame *save);
void G_RunPreFrame();
void G_SendClientMessages();
void G_ArchiveSpecialEntityInfo(const entityState_t *es, MemoryFile *memFile);
void G_ShutdownGame(int freeScripts);
ServerFrameSmoothStatus G_RunFrame(ServerFrameExtent extent, int timeCap);
void G_LoadLevel();

// g_scr_main.cpp
BuiltinFunction Scr_GetFunction(const char **pName, int *type);
BuiltinMethod Scr_GetMethod(const char **pName, int *type);

// actor.cpp
XAnimTree_s *G_AllocAnimClientTree();
void G_FreeAnimClientTree(XAnimTree_s *tree);
void G_GetClientActorIndexAndTeam(int iEntNum, int *actorIndex, int *team);
int G_GetClientActorFriendlyIndex(int iEntNum);

// g_weapon.cpp
int G_GetWeaponIndexForName(const char *name);

// g_utils.cpp
void G_SetModelIndex(int modelIndex, const char *name);
void G_SetClientDemoTime(int time);
void G_SetClientDemoServerSnapTime(int time);
void G_ClearDemoEntities();
void G_UpdateDemoEntity(entityState_t *es);
int G_GetEntAnimTreeId(int entnum);
XAnimTree_s *G_GetEntAnimTreeForId(int entnum, int id);
void G_DObjCalcPose(gentity_t *ent);

// g_svcmds.cpp
qboolean ConsoleCommand();

// g_save.cpp
void G_SaveError(errorParm_t code, const char *fmt, ...);
void G_SetPendingLoadName(const char *filename);
void G_ClearPersistent();
qboolean G_SaveGame(const PendingSave *pendingSave, int checksum);

// g_spawn.cpp
void Scr_GetObjectField(unsigned int classnum, int entnum, int offset);
int Scr_SetObjectField(unsigned int classnum, int entnum, int offset);

// g_client.cpp
char *ClientConnect(int clientNum);

// g_scr_vehicle.cpp
int G_GetClientTankIndex(int iEntNum);

// g_cmds.cpp
void ClientCommand(int clientNum, const char *s);

// g_active.cpp
void ClientThink(int clientNum);

// g_actor_prone.cpp
actor_prone_info_t *G_GetClientActorProneInfoFromEntNum(int iEntNum);

// g_debug.cpp
void G_DebugLine(const float *start, const float *end, const float *color, qboolean depthTest, int duration);
void G_DebugBox(const float *origin, const float *mins, const float *maxs, float yaw, const float *color, qboolean depthTest, int duration);

// g_load_utils.cpp
unsigned int G_NewString(const char *string);

// g_weapon_load_obj.cpp
bool G_ParseWeaponAccurayGraphs(WeaponDef *weaponDef);

// mission_dvarlist.cpp
extern const char *missionDvarList[];
