#pragma once

#define GAMEVERSION "Call of Duty 2"
#define GAME_VERSION "cod-sp"

#define MAX_HUDELEMENTS 256
#define MAX_OBJECTIVES 16
#define MAX_SHELLSHOCKS 16
#define MAX_SCRIPT_MENUS 32
#define MAX_HINTSTRINGS 32
#define MAX_TURRETS 32
#define MAX_EFFECT_NAMES 64
#define MAX_EFFECT_TAGS 256
#define MAX_WEAPONS         128  // (SA) and yet more!
#define MAX_TRIGGERS 256
#define EVENT_PARM_MAX 2048
#define MAX_DROPPED_WEAPONS 32
#define MAX_SOUNDALIASES 256 // configstring
#define MAX_TAGS 32
#define MAX_SHADERS 128
#define MAX_LOCALIZED_STRINGS 512
#define MAX_SPAWN_VARS 64
#define MAX_SPAWN_VARS_CHARS 2048

typedef unsigned short scr_string_t;
typedef unsigned short EventParm;
typedef unsigned short SoundAlias;
typedef int scr_func_t;
typedef unsigned short scr_thread_t;

typedef struct gclient_s gclient_t;
typedef struct gentity_s gentity_t;
typedef struct actor_goal_s actor_goal_t;
typedef struct actor_prone_info_s actor_prone_info_t;
typedef struct actor_s actor_t;
typedef struct ai_funcs_s ai_funcs_t;
typedef struct animscripted_s animscripted_t;
typedef struct badplace_arc_s badplace_arc_t;
typedef struct pathlink_s pathlink_t;
typedef struct qtime_s qtime_t;
typedef struct scr_anim_s scr_anim_t;
typedef struct scr_vehicle_s scr_vehicle_t;
typedef struct sentient_info_s sentient_info_t;
typedef struct sentient_s sentient_t;
typedef struct tagInfo_s tagInfo_t;
typedef struct vis_cache_s vis_cache_t;
struct MemoryFile;
struct SaveGame;
struct XAnimTree_s;
struct actorBackup_s;
struct actor_physics_t;
struct ai_suppression_t;
struct corpseInfo_t;
struct game_hudelem_s;
struct path_t;
struct path_trim_t;
struct pathnode_t;
struct pathnode_tree_t;
struct pathsort_t;
struct potential_threat_t;
struct saveField_t;
struct scr_animscript_t;
struct scr_animtree_t;
struct vehicle_pathpos_t;

typedef struct
{
	bool spawnVarsValid;
	int numSpawnVars;
	char *spawnVars[MAX_SPAWN_VARS][2]; // key / value pairs
	int numSpawnVarChars;
	char spawnVarChars[MAX_SPAWN_VARS_CHARS];
} SpawnVar;


typedef enum
{
	TEAM_FREE = 0,
	TEAM_BAD = 0,
	TEAM_AXIS = 1,
	TEAM_ALLIES = 2,
	TEAM_NEUTRAL = 3,
	TEAM_DEAD = 4,
	TEAM_NUM_TEAMS = 5
} team_t;


typedef enum
{
	TR_STATIONARY,
	TR_INTERPOLATE,
	TR_LINEAR,
	TR_LINEAR_STOP,
	TR_SINE,
	TR_GRAVITY,
	TR_GRAVITY_PAUSED,
	TR_ACCELERATE,
	TR_DECCELERATE
} trType_t;

typedef struct
{
	trType_t trType;
	int trTime;
	int trDuration;
	vec3_t trBase;
	vec3_t trDelta;
} trajectory_t;

typedef struct entityState_s
{
	byte eType;
	byte surfType;
	byte weapon;
	union
	{
		byte scale;
		byte eventParm2;
	};
	EventParm eventParm;
	SoundAlias loopSound;
	unsigned short number;
	unsigned short otherEntityNum;
	unsigned short groundEntityNum;
	union
	{
		unsigned short brushmodel;
		unsigned short item;
	} index;
	int eFlags;
	trajectory_t pos;
	trajectory_t apos;
	int time;
	int time2;
	vec3_t origin2;
	vec3_t angles2;
	int constantLight;
	int solid;
	int eventSequence;
	byte events[4];
	EventParm eventParms[4];
	float leanf;
	int dmgFlags;
	int useCount;
} entityState_t;

typedef struct
{
	byte linked;
	byte bmodel;
	byte svFlags;
	byte eventType;
	byte inuse;
	vec3_t mins;
	vec3_t maxs;
	int contents;
	vec3_t absmin;
	vec3_t absmax;
	vec3_t currentOrigin;
	vec3_t currentAngles;
	int ownerNum;
	int eventTime;
} entityShared_t;

enum objectiveState_t
{
	OBJST_EMPTY = 0x0,
	OBJST_ACTIVE = 0x1,
	OBJST_INVISIBLE = 0x2,
	OBJST_DONE = 0x3,
	OBJST_CURRENT = 0x4,
	OBJST_FAILED = 0x5,
	OBJST_NUMSTATES = 0x6,
};


typedef enum
{
	HE_TYPE_FREE = 0,
	HE_TYPE_TEXT = 1,
	HE_TYPE_VALUE = 2,
	HE_TYPE_MATERIAL = 3,
	HE_TYPE_TIMER_DOWN = 4,
	HE_TYPE_TIMER_UP = 5,
	HE_TYPE_TENTHS_TIMER_DOWN = 6,
	HE_TYPE_TENTHS_TIMER_UP = 7,
	HE_TYPE_CLOCK_DOWN = 8,
	HE_TYPE_CLOCK_UP = 9,
	HE_TYPE_WAYPOINT = 10,
	HE_TYPE_COUNT = 11
} he_type_t;


typedef struct
{
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
} hudelem_colorsplit_t;

typedef union
{
	hudelem_colorsplit_t split;
	int rgba;
} hudelem_color_t;

typedef struct hudelem_s
{
	int type;
	float x;
	float y;
	float z;
	float fontScale;
	int font;
	int alignOrg;
	int alignScreen;
	hudelem_color_t color;
	hudelem_color_t fromColor;
	int fadeStartTime;
	int fadeTime;
	int label;
	int width;
	int height;
	int materialIndex;
	int fromWidth;
	int fromHeight;
	int scaleStartTime;
	int scaleTime;
	float fromX;
	float fromY;
	int fromAlignOrg;
	int fromAlignScreen;
	int moveStartTime;
	int moveTime;
	int time;
	int duration;
	float value;
	int text;
	float sort;
	hudelem_color_t foreground;
} hudelem_t;


typedef struct
{
	float yaw;
	int timer;
	int transIndex;
	int flags;
} MantleState;

enum statIndex_t
{
	STAT_HEALTH,
	STAT_DEAD_YAW,
	STAT_MAX_HEALTH,
	MAX_STATS = 4 // Original name unknown.
};

typedef struct playerState_s
{
	int commandTime;
	int pm_type;
	int bobCycle;
	int pm_flags;
	int pm_time;
	vec3_t origin;
	vec3_t velocity;
	vec2_t oldVelocity;
	int weaponTime;
	int weaponDelay;
	int grenadeTimeLeft;
	int weaponRestrictKickTime;
	int foliageSoundTime;
	int gravity;
	float leanf;
	int speed;
	int delta_angles[3];
	int groundEntityNum;
	vec3_t vLadderVec;
	int jumpTime;
	float jumpOriginZ;
	int movementDir;
	int eFlags;
	int eventSequence;
	int events[4];
	int eventParms[4];
	int oldEventSequence;
	int clientNum;
	int offHandIndex;
	int weapon;
	int weaponstate;
	float fWeaponPosFrac;
	int adsDelayTime;
	int viewmodelIndex;
	vec3_t viewangles;
	int viewHeightTarget;
	float viewHeightCurrent;
	int viewHeightLerpTime;
	int viewHeightLerpTarget;
	qboolean viewHeightLerpDown;
	float viewHeightLerpPosAdj;
	vec2_t viewAngleClampBase;
	vec2_t viewAngleClampRange;
	int damageEvent;
	int damageYaw;
	int damagePitch;
	int damageCount;
	int stats[MAX_STATS];
	int ammo[MAX_WEAPONS];
	int ammoclip[MAX_WEAPONS];
	int weapons[4];
	char weaponslots[8];
	int weaponrechamber[4];
	vec3_t mins;
	vec3_t maxs;
	float proneDirection;
	float proneDirectionPitch;
	float proneTorsoPitch;
	int viewlocked;
	int viewlocked_entNum;
	vec3_t linkAngles;
	int cursorHint;
	int cursorHintString;
	int cursorHintEntIndex;
	float fTorsoHeight;
	float fTorsoPitch;
	float fWaistPitch;
	float holdBreathScale;
	int holdBreathTimer;
	MantleState mantleState;
	int entityEventSequence;
	int weapAnim;
	float aimSpreadScale;
	int shellshockIndex;
	int shellshockTime;
	int shellshockDuration;
	struct
	{
		hudelem_t elem[MAX_HUDELEMENTS];
	} hud;
} playerState_t;


typedef struct game_hudelem_field_s
{
	const char *name;
	int ofs;
	int type;
	int mask;
	int shift;
	void (*setter)(game_hudelem_s *, int);
	void (*getter)(game_hudelem_s *, int);
} game_hudelem_field_t;

typedef struct ent_field_s
{
	const char *name;
	int ofs;
	int type;
	void (*callback)(gentity_s *, int);
} ent_field_t;

typedef struct client_fields_s
{
	const char *name;
	int ofs;
	int type;
	void (*setter)(gclient_s *, const client_fields_s *);
	void (*getter)(gclient_s *, const client_fields_s *);
} client_fields_t;

enum scr_class_num_t
{
	CLASS_NUM_ENTITY,
	CLASS_NUM_HUDELEM,
	CLASS_NUM_PATHNODE,
	CLASS_NUM_VEHICLENODE,
	CLASS_NUM_COUNT
};

struct scr_entref_t
{
	unsigned short entnum;
	unsigned short classnum;
};


typedef void (*BuiltinFunction)();


#include "../bgame/bg_public.h"


typedef struct
{
	unsigned short emptystring;
	unsigned short active;
	unsigned short angle_deltas;
	unsigned short bullethit;
	unsigned short enemy;
	unsigned short count;
	unsigned short current;
	unsigned short crouch;
	unsigned short damage;
	unsigned short damage_armor;
	unsigned short death;
	unsigned short deathplant;
	unsigned short dlight;
	unsigned short done;
	unsigned short empty;
	unsigned short entity;
	unsigned short face_angle;
	unsigned short face_current;
	unsigned short face_default;
	unsigned short face_direction;
	unsigned short face_enemy;
	unsigned short face_enemy_or_motion;
	unsigned short face_goal;
	unsigned short face_motion;
	unsigned short face_point;
	unsigned short fraction;
	unsigned short failed;
	unsigned short goal;
	unsigned short gravity;
	unsigned short grenade;
	unsigned short grenade_danger;
	unsigned short info_notnull;
	unsigned short info_player_deathmatch;
	unsigned short invisible;
	unsigned short key1;
	unsigned short key2;
	unsigned short killanimscript;
	unsigned short left;
	unsigned short max_time;
	unsigned short infinite_energy;
	unsigned short menuresponse;
	unsigned short min_energy;
	unsigned short min_time;
	unsigned short movedone;
	unsigned short noclass;
	unsigned short noclip;
	unsigned short nogravity;
	unsigned short normal;
	unsigned short pain;
	unsigned short pickup;
	unsigned short player;
	unsigned short position;
	unsigned short prone;
	unsigned short reached_end_node;
	unsigned short reached_wait_node;
	unsigned short reached_wait_speed;
	unsigned short right;
	unsigned short rocket;
	unsigned short rotatedone;
	unsigned short sound_blend;
	unsigned short script_brushmodel;
	unsigned short script_model;
	unsigned short script_origin;
	unsigned short script_vehicle;
	unsigned short script_vehicle_corpse;
	unsigned short script_vehicle_collmap;
	unsigned short front_left;
	unsigned short front_right;
	unsigned short back_left;
	unsigned short back_right;
	unsigned short middle_left;
	unsigned short middle_right;
	unsigned short spawned;
	unsigned short stand;
	unsigned short surfacetype;
	unsigned short target_script_trigger;
	unsigned short tempEntity;
	unsigned short touch;
	unsigned short trigger;
	unsigned short trigger_use;
	unsigned short trigger_use_touch;
	unsigned short trigger_damage;
	unsigned short trigger_lookat;
	unsigned short truck_cam;
	unsigned short turret_fire;
	unsigned short turret_on_target;
	unsigned short turret_on_vistarget;
	unsigned short turret_deactivate;
	unsigned short worldspawn;
	unsigned short auto_ai;
	unsigned short auto_nonai;
	unsigned short manual;
	unsigned short manual_ai;
	unsigned short turretstatechange;
	unsigned short turretownerchange;
	unsigned short nophysics;
	unsigned short none;
	unsigned short obstacle;
	unsigned short world;
	unsigned short groundEntChanged;
	unsigned short _custom_;
	unsigned short stop;
	unsigned short stop_soon;
	unsigned short walk;
	unsigned short run;
	unsigned short movemode;
	unsigned short binocular_enter;
	unsigned short binocular_exit;
	unsigned short binocular_fire;
	unsigned short binocular_release;
	unsigned short binocular_drop;
	unsigned short zonly_physics;
	unsigned short ignore;
	unsigned short prefer;
	unsigned short better;
	unsigned short node_out_of_range;
	unsigned short always;
	unsigned short never;
	unsigned short low_priority;
	unsigned short high_priority;
	unsigned short receiver;
	unsigned short snd_enveffectsprio_level;
	unsigned short snd_enveffectsprio_shellshock;
	unsigned short snd_channelvolprio_holdbreath;
	unsigned short snd_channelvolprio_pain;
	unsigned short snd_channelvolprio_shellshock;
	unsigned short tag_origin;
	unsigned short tag_aim;
	unsigned short tag_aim_animated;
	unsigned short tag_flash;
	unsigned short tag_flash_11;
	unsigned short tag_flash_2;
	unsigned short tag_flash_22;
	unsigned short tag_weapon;
	unsigned short grenade_return_hand_tag;
	unsigned short tag_eye;
	unsigned short tag_butt;
	unsigned short tag_wheel_front_left;
	unsigned short tag_wheel_front_right;
	unsigned short tag_wheel_back_left;
	unsigned short tag_wheel_back_right;
	unsigned short tag_wheel_middle_left;
	unsigned short tag_wheel_middle_right;
	unsigned short tag_player;
	unsigned short tag_detach;
	unsigned short tag_popout;
	unsigned short tag_body;
	unsigned short tag_turret;
	unsigned short tag_barrel;
	unsigned short tag_brass;
	unsigned short tag_camera;
	unsigned short tag_weapon_left;
	unsigned short tag_weapon_right;
} scr_const_t;

extern scr_const_t scr_const;

typedef struct game_hudelem_s
{
	hudelem_t elem;
} game_hudelem_t;


extern unsigned char riflePriorityMap[];
extern unsigned char bulletPriorityMap[];

typedef enum
{
	EV_NONE,
	EV_FOOTSTEP_RUN_DEFAULT,
	EV_FOOTSTEP_RUN_BARK,
	EV_FOOTSTEP_RUN_BRICK,
	EV_FOOTSTEP_RUN_CARPET,
	EV_FOOTSTEP_RUN_CLOTH,
	EV_FOOTSTEP_RUN_CONCRETE,
	EV_FOOTSTEP_RUN_DIRT,
	EV_FOOTSTEP_RUN_FLESH,
	EV_FOOTSTEP_RUN_FOLIAGE,
	EV_FOOTSTEP_RUN_GLASS,
	EV_FOOTSTEP_RUN_GRASS,
	EV_FOOTSTEP_RUN_GRAVEL,
	EV_FOOTSTEP_RUN_ICE,
	EV_FOOTSTEP_RUN_METAL,
	EV_FOOTSTEP_RUN_MUD,
	EV_FOOTSTEP_RUN_PAPER,
	EV_FOOTSTEP_RUN_PLASTER,
	EV_FOOTSTEP_RUN_ROCK,
	EV_FOOTSTEP_RUN_SAND,
	EV_FOOTSTEP_RUN_SNOW,
	EV_FOOTSTEP_RUN_WATER,
	EV_FOOTSTEP_RUN_WOOD,
	EV_FOOTSTEP_RUN_ASPHALT,
	EV_FOOTSTEP_WALK_DEFAULT,
	EV_FOOTSTEP_WALK_BARK,
	EV_FOOTSTEP_WALK_BRICK,
	EV_FOOTSTEP_WALK_CARPET,
	EV_FOOTSTEP_WALK_CLOTH,
	EV_FOOTSTEP_WALK_CONCRETE,
	EV_FOOTSTEP_WALK_DIRT,
	EV_FOOTSTEP_WALK_FLESH,
	EV_FOOTSTEP_WALK_FOLIAGE,
	EV_FOOTSTEP_WALK_GLASS,
	EV_FOOTSTEP_WALK_GRASS,
	EV_FOOTSTEP_WALK_GRAVEL,
	EV_FOOTSTEP_WALK_ICE,
	EV_FOOTSTEP_WALK_METAL,
	EV_FOOTSTEP_WALK_MUD,
	EV_FOOTSTEP_WALK_PAPER,
	EV_FOOTSTEP_WALK_PLASTER,
	EV_FOOTSTEP_WALK_ROCK,
	EV_FOOTSTEP_WALK_SAND,
	EV_FOOTSTEP_WALK_SNOW,
	EV_FOOTSTEP_WALK_WATER,
	EV_FOOTSTEP_WALK_WOOD,
	EV_FOOTSTEP_WALK_ASPHALT,
	EV_FOOTSTEP_PRONE_DEFAULT,
	EV_FOOTSTEP_PRONE_BARK,
	EV_FOOTSTEP_PRONE_BRICK,
	EV_FOOTSTEP_PRONE_CARPET,
	EV_FOOTSTEP_PRONE_CLOTH,
	EV_FOOTSTEP_PRONE_CONCRETE,
	EV_FOOTSTEP_PRONE_DIRT,
	EV_FOOTSTEP_PRONE_FLESH,
	EV_FOOTSTEP_PRONE_FOLIAGE,
	EV_FOOTSTEP_PRONE_GLASS,
	EV_FOOTSTEP_PRONE_GRASS,
	EV_FOOTSTEP_PRONE_GRAVEL,
	EV_FOOTSTEP_PRONE_ICE,
	EV_FOOTSTEP_PRONE_METAL,
	EV_FOOTSTEP_PRONE_MUD,
	EV_FOOTSTEP_PRONE_PAPER,
	EV_FOOTSTEP_PRONE_PLASTER,
	EV_FOOTSTEP_PRONE_ROCK,
	EV_FOOTSTEP_PRONE_SAND,
	EV_FOOTSTEP_PRONE_SNOW,
	EV_FOOTSTEP_PRONE_WATER,
	EV_FOOTSTEP_PRONE_WOOD,
	EV_FOOTSTEP_PRONE_ASPHALT,
	EV_JUMP_DEFAULT,
	EV_JUMP_BARK,
	EV_JUMP_BRICK,
	EV_JUMP_CARPET,
	EV_JUMP_CLOTH,
	EV_JUMP_CONCRETE,
	EV_JUMP_DIRT,
	EV_JUMP_FLESH,
	EV_JUMP_FOLIAGE,
	EV_JUMP_GLASS,
	EV_JUMP_GRASS,
	EV_JUMP_GRAVEL,
	EV_JUMP_ICE,
	EV_JUMP_METAL,
	EV_JUMP_MUD,
	EV_JUMP_PAPER,
	EV_JUMP_PLASTER,
	EV_JUMP_ROCK,
	EV_JUMP_SAND,
	EV_JUMP_SNOW,
	EV_JUMP_WATER,
	EV_JUMP_WOOD,
	EV_JUMP_ASPHALT,
	EV_LANDING_DEFAULT,
	EV_LANDING_BARK,
	EV_LANDING_BRICK,
	EV_LANDING_CARPET,
	EV_LANDING_CLOTH,
	EV_LANDING_CONCRETE,
	EV_LANDING_DIRT,
	EV_LANDING_FLESH,
	EV_LANDING_FOLIAGE,
	EV_LANDING_GLASS,
	EV_LANDING_GRASS,
	EV_LANDING_GRAVEL,
	EV_LANDING_ICE,
	EV_LANDING_METAL,
	EV_LANDING_MUD,
	EV_LANDING_PAPER,
	EV_LANDING_PLASTER,
	EV_LANDING_ROCK,
	EV_LANDING_SAND,
	EV_LANDING_SNOW,
	EV_LANDING_WATER,
	EV_LANDING_WOOD,
	EV_LANDING_ASPHALT,
	EV_LANDING_PAIN_DEFAULT,
	EV_LANDING_PAIN_BARK,
	EV_LANDING_PAIN_BRICK,
	EV_LANDING_PAIN_CARPET,
	EV_LANDING_PAIN_CLOTH,
	EV_LANDING_PAIN_CONCRETE,
	EV_LANDING_PAIN_DIRT,
	EV_LANDING_PAIN_FLESH,
	EV_LANDING_PAIN_FOLIAGE,
	EV_LANDING_PAIN_GLASS,
	EV_LANDING_PAIN_GRASS,
	EV_LANDING_PAIN_GRAVEL,
	EV_LANDING_PAIN_ICE,
	EV_LANDING_PAIN_METAL,
	EV_LANDING_PAIN_MUD,
	EV_LANDING_PAIN_PAPER,
	EV_LANDING_PAIN_PLASTER,
	EV_LANDING_PAIN_ROCK,
	EV_LANDING_PAIN_SAND,
	EV_LANDING_PAIN_SNOW,
	EV_LANDING_PAIN_WATER,
	EV_LANDING_PAIN_WOOD,
	EV_LANDING_PAIN_ASPHALT,
	EV_FOLIAGE_SOUND,
	EV_STANCE_FORCE_STAND,
	EV_STANCE_FORCE_CROUCH,
	EV_STANCE_FORCE_PRONE,
	EV_STEP_VIEW,
	EV_ITEM_PICKUP,
	EV_AMMO_PICKUP,
	EV_NOAMMO,
	EV_EMPTYCLIP,
	EV_EMPTY_OFFHAND,
	EV_RESET_ADS,
	EV_RELOAD,
	EV_RELOAD_FROM_EMPTY,
	EV_RELOAD_START,
	EV_RELOAD_END,
	EV_RAISE_WEAPON,
	EV_PUTAWAY_WEAPON,
	EV_WEAPON_ALT,
	EV_PULLBACK_WEAPON,
	EV_FIRE_WEAPON,
	EV_FIRE_WEAPONB,
	EV_FIRE_WEAPON_LASTSHOT,
	EV_RECHAMBER_WEAPON,
	EV_EJECT_BRASS,
	EV_MELEE_SWIPE,
	EV_FIRE_MELEE,
	EV_PREP_OFFHAND,
	EV_USE_OFFHAND,
	EV_SWITCH_OFFHAND,
	EV_BINOCULAR_ENTER,
	EV_BINOCULAR_EXIT,
	EV_BINOCULAR_FIRE,
	EV_BINOCULAR_RELEASE,
	EV_BINOCULAR_DROP,
	EV_MELEE_HIT,
	EV_MELEE_MISS,
	EV_FIRE_WEAPON_MG42,
	EV_FIRE_QUADBARREL_1,
	EV_FIRE_QUADBARREL_2,
	EV_BULLET_TRACER,
	EV_SOUND_ALIAS,
	EV_SOUND_ALIAS_AS_MASTER,
	EV_SOUND_ALIAS_NOTIFY,
	EV_SOUND_ALIAS_NOTIFY_AS_MASTER,
	EV_BULLET_HIT_SMALL,
	EV_BULLET_HIT_LARGE,
	EV_SHOTGUN_HIT,
	EV_BULLET_HIT_AP,
	EV_BULLET_HIT_CLIENT_SMALL,
	EV_BULLET_HIT_CLIENT_LARGE,
	EV_POTATO_BOUNCE,
	EV_GRENADE_BOUNCE,
	EV_GRENADE_EXPLODE,
	EV_ROCKET_EXPLODE,
	EV_ROCKET_EXPLODE_NOMARKS,
	EV_CUSTOM_EXPLODE,
	EV_CUSTOM_EXPLODE_NOMARKS,
	EV_BULLET,
	EV_PLAY_FX,
	EV_PLAY_FX_ON_TAG,
	EV_EARTHQUAKE,
	EV_GRENADE_SUICIDE,
	EV_NO_FRAG_GRENADE_HINT,
	EV_NO_SMOKE_GRENADE_HINT,
	EV_MAX_EVENTS
} entity_event_t;

// const (.rodata) only in the TUs that use it; elsewhere the facts assume the .data copy
#ifndef SCE_CONST
#define SCE_CONST
#endif
extern SCE_CONST int singleClientEvents[];

enum entityType_t
{
	ET_GENERAL = 0x0,
	ET_PLAYER = 0x1,
	ET_ITEM = 0x2,
	ET_MISSILE = 0x3,
	ET_INVISIBLE = 0x4,
	ET_SCRIPTMOVER = 0x5,
	ET_SOUND_BLEND = 0x6,
	ET_LOOP_FX = 0x7,
	ET_MG42 = 0x8,
	ET_ACTOR = 0x9,
	ET_ACTOR_SPAWNER = 0xA,
	ET_ACTOR_CORPSE = 0xB,
	ET_VEHICLE = 0xC,
	ET_VEHICLE_CORPSE = 0xD,
	ET_VEHICLE_COLLMAP = 0xE,
	ET_EVENTS = 0xF,
};

enum meansOfDeath_t
{
	MOD_UNKNOWN = 0x0,
	MOD_PISTOL_BULLET = 0x1,
	MOD_RIFLE_BULLET = 0x2,
	MOD_GRENADE = 0x3,
	MOD_GRENADE_SPLASH = 0x4,
	MOD_PROJECTILE = 0x5,
	MOD_PROJECTILE_SPLASH = 0x6,
	MOD_MELEE = 0x7,
	MOD_HEAD_SHOT = 0x8,
	MOD_CRUSH = 0x9,
	MOD_TELEFRAG = 0xA,
	MOD_FALLING = 0xB,
	MOD_SUICIDE = 0xC,
	MOD_TRIGGER_HURT = 0xD,
	MOD_EXPLOSIVE = 0xE,
	MOD_NUM = 0xF,
};

extern const char *hintStrings[];

enum hintType_t
{
	HINT_NONE,
	HINT_NOICON,
	HINT_ACTIVATE,
	HINT_HEALTH,
	HINT_FRIENDLY
};


struct spawn_t
{
	const char *name;
	void (*spawn)(gentity_s *ent);
};

struct useList_t
{
	gentity_s *ent;
	float score;
};

typedef unsigned short modelNameIndex_t;

enum cs_index_t
{
	CS_GAME_VERSION = 2,
	CS_AMBIENT = 3,
	CS_MESSAGE = 4,
	CS_ITEMS = 7,
	CS_CULLDIST = 8,
	CS_SUNLIGHT = 9,
	CS_NORTHYAW = 10,
	CS_FRIEND_OVERLAY = 11,
	CS_OBJECTIVES = 13,
	CS_MODELS = 29,
	CS_SOUND_ALIASES = 285,
	CS_EFFECT_NAMES = 797,
	CS_EFFECT_TAGS = 861,
	CS_SHELLSHOCKS = 1117,
	CS_SCRIPT_MENUS = 1197,
	CS_HINTSTRINGS = 1229,
	CS_LOCALIZED_STRINGS = 1261,
	CS_SHADERS = 1773
};

enum
{
	ENTFIELD_ENTITY = 0x0,
	ENTFIELD_SENTIENT = 0x4000,
	ENTFIELD_ACTOR = 0x8000,
	ENTFIELD_CLIENT = 0xC000,
	ENTFIELD_MASK = 0xC000,
};

enum SND_ENVEFFECTPRIO
{
	SND_ENVEFFECTPRIO_NONE = 0x0,
	SND_ENVEFFECTPRIO_LEVEL = 0x1,
	SND_ENVEFFECTPRIO_SHELLSHOCK = 0x2,
	SND_ENVEFFECTPRIO_COUNT = 0x3,
};

enum SND_CHANNELVOLPRIO
{
	SND_CHANNELVOLPRIO_NONE = 0x0,
	SND_CHANNELVOLPRIO_HOLDBREATH = 0x1,
	SND_CHANNELVOLPRIO_PAIN = 0x2,
	SND_CHANNELVOLPRIO_SHELLSHOCK = 0x3,
	SND_CHANNELVOLPRIO_COUNT = 0x4,
};

enum fixed_link_t
{
	FIXED_LINK_ANGLES = 0x0,
	FIXED_LINK_ANGLES_YAW_ONLY = 0x1,
	FIXED_LINK_ANGLES_NONE = 0x2,
};

extern const char *modNames[];

extern vec3_t playerMins;
extern vec3_t playerMaxs;

//#define	ITEM_RADIUS			15		// item sizes are needed for client side pickup detection
#define ITEM_RADIUS     1 // Rafael changed the radius so that the items would fit in the 3 new containers

#define FOFS( x ) ( (intptr_t)&( ( (gentity_t *)0 )->x ) )

// entity->svFlags
// the server does not know how to interpret most of the values
// in entityStates (level eType), so the game must explicitly flag
// special server behaviors
#define	SVF_NOCLIENT  0x00000001 // don't send entity to clients, even if it has effects
#define	SVF_BODY      0x00000002 // player or corpse
#define	SVF_MODEL     0x00000004 // can be player model, script model, item.
#define	SVF_BROADCAST 0x00000008 // send to all connected clients
#define SVF_CYLINDER  0x00000010 // trigger_radius and few other things
#define SVF_DISK      0x00000020 // trigger_disk and few other things

// damage flags
#define DAMAGE_RADIUS               0x00000001  // damage was indirect
#define DAMAGE_NO_ARMOR             0x00000002  // Gordon: do less knockback
#define DAMAGE_NO_KNOCKBACK         0x00000008  // do not affect velocity, just view angles
#define DAMAGE_NO_PROTECTION        0x00000020  // armor, shields, invulnerability, and godmode have no effect
#define DAMAGE_PASSTHRU             0x00000040  // distance falloff

// gentity->flags
#define FL_GODMODE                0x0000001
#define FL_DEMI_GODMODE           0x0000002
#define FL_NOTARGET               0x0000004
#define FL_DODGE_LEFT             0x0000008
#define FL_DODGE_RIGHT            0x0000010
#define FL_NO_KNOCKBACK           0x0000020
#define FL_DROPPED_ITEM           0x0000040
#define FL_NODRAW                 0x0000080
#define FL_DYNAMICPATH            0x0000100
#define FL_AUTO_BLOCKPATHS        0x0000200
#define FL_OBSTACLE               0x0000400
#define FL_SUPPORTS_LINKTO        0x0000800
#define FL_NO_AUTO_ANIM_UPDATE    0x0001000
#define FL_SUPPORTS_ANIMSCRIPTED  0x0002000
#define FL_GRENADE_TOUCH_DAMAGE   0x0004000
#define FL_NO_GRENADE_BOUNCE      0x0008000
#define FL_MISSILE_DESTABILIZED   0x0010000
#define FL_STABLE_MISSILES        0x0020000

#define ENT_HANDLER_NULL               0
#define ENT_HANDLER_ACTOR_INIT         1
#define ENT_HANDLER_ACTOR              2
#define ENT_HANDLER_ACTOR_CORPSE       3
#define ENT_HANDLER_TRIGGER_MULTIPLE   4
#define ENT_HANDLER_FRIENDLYCHAIN      5
#define ENT_HANDLER_TRIGGER_HURT       6
#define ENT_HANDLER_TRIGGER_HURT_TOUCH 7
#define ENT_HANDLER_TRIGGER_DAMAGE     8
#define ENT_HANDLER_VEHICLE_INIT       9
#define ENT_HANDLER_VEHICLE            10
#define ENT_HANDLER_VEHICLE_FREE       11
#define ENT_HANDLER_SCRIPT_MOVER       12
#define ENT_HANDLER_SCRIPT_MODEL       13
#define ENT_HANDLER_GRENADE            14
#define ENT_HANDLER_ROCKET             15
#define ENT_HANDLER_SPAWN_POINT        16
#define ENT_HANDLER_CLIENT             17
#define ENT_HANDLER_CLIENT_DEAD        18
#define ENT_HANDLER_HEAD_HIT           19
#define ENT_HANDLER_TURRET_INIT        20
#define ENT_HANDLER_TURRET             21
#define ENT_HANDLER_DROPPED_ITEM       22
#define ENT_HANDLER_ITEM_INIT          23
#define ENT_HANDLER_ITEM               24
#define ENT_HANDLER_TRIGGER_USE        25

#define SAY_ALL 0
#define SAY_TEAM 1
#define SAY_TELL 2

#define ACTIVE_TURRET 2

typedef enum
{
	SV_FRAME_DO_ALL,
	SV_FRAME_DO_SMOOTHING
} ServerFrameExtent;

typedef enum
{
	SV_FRAME_SMOOTH_MORE,
	SV_FRAME_SMOOTH_DONE
} ServerFrameSmoothStatus;

#include "../server/server.h"
#include "game_public.h"

// g_utils.cpp
void G_TraceCapsule(trace_t *results, const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum, int contentmask);
int G_TraceCapsuleComplete(const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum, int contentmask);
