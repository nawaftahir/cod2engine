#include "g_local.h"
#include "savememory.h"
#include "../universal/profile.h"

// build date of the 1.3 release
#define BUILD_DATE "Mar 30 2006"

extern const dvar_t *cg_hudCompassMaxRange;

static const char *g_entinfoNames[] =
{
	"off",
	"all ents / draw lines / draw info",
	"selected ent / draw lines / draw info",
	"selected ent / draw info",
	"all ents / draw goal lines and radii",
	"selected ent / draw goal lines and radii",
	NULL
};

ALIGNED(128) level_locals_t level;
ALIGNED(128) gentity_t g_entities[MAX_GENTITIES];
sentient_t g_sentients[33];
static ALIGNED(128) actor_t g_actors[MAX_ACTORS];
static ALIGNED(128) gclient_t g_clients[1];
char g_nextMap[64];

dvar_t *g_gameskill;
dvar_t *g_reloading;
dvar_t *g_speed;
dvar_t *g_gravity;
dvar_t *g_cheats;
dvar_t *g_knockback;
dvar_t *g_useholdtime;
dvar_t *g_debugDamage;
dvar_t *g_debugBullets;
dvar_t *g_weaponAmmoPools;
dvar_t *g_vehicleDrawPath;
dvar_t *g_vehicleDebug;
dvar_t *g_vehicleTexScrollScale;
dvar_t *g_listEntity;
dvar_t *g_entinfo;
dvar_t *g_entinfo_maxdist;
dvar_t *g_entinfo_scale;
dvar_t *g_entinfo_AIOnly;
dvar_t *g_drawEntBBoxes;
dvar_t *g_drawGrenadeHints;
dvar_t *g_deathDelay;
dvar_t *g_ai;
dvar_t *g_spawnai;
dvar_t *ai_corpseCount;
dvar_t *ai_showNodes;
dvar_t *ai_showNodesDist;
dvar_t *ai_showNearestNode;
dvar_t *ai_showFriendlyChains;
dvar_t *ai_showVisData;
dvar_t *ai_showVisDataDist;
dvar_t *ai_showPaths;
dvar_t *ai_showPotentialThreatDir;
dvar_t *ai_moveOrientMode;
dvar_t *ai_debugFindPath;
dvar_t *ai_debugFindPathDirect;
dvar_t *ai_debugFindPathWidth;
dvar_t *ai_debugFindPathLock;
dvar_t *ai_debugAnimDeltas;
dvar_t *ai_debugGrenadeFailSafe;
dvar_t *ai_debugMayMove;
dvar_t *ai_debugGrenadeHintArc;
dvar_t *ai_ShowCanshootChecks;
dvar_t *ai_debugThreat;
dvar_t *ai_debugCoverEntityNum;
dvar_t *ai_showBadPlaces;
dvar_t *ai_showDodge;
dvar_t *ai_noDodge;
dvar_t *ai_debugCoverSelection;
dvar_t *ai_debugThreatSelection;
dvar_t *ai_showRegion;
// Unused; original name unknown.
int gUnref10, gUnref12, gUnref122;
dvar_t *ai_debugCoverNode;
dvar_t *ai_showClaimedNode;
dvar_t *ai_playerNearAccuracy;
dvar_t *ai_playerNearRange;
dvar_t *ai_playerFarAccuracy;
dvar_t *ai_playerFarRange;
dvar_t *ai_badPathSpam;
dvar_t *ai_vsPlayerUseAccuGraphOnly;
dvar_t *ai_debugEntIndex;
dvar_t *player_deathInvulnerableTime;
dvar_t *player_deathInvulnerableToMelee;
dvar_t *g_player_maxhealth;
dvar_t *g_player_deathInvulnerableTime;
dvar_t *g_NoScriptSpam;
dvar_t *g_connectpaths;
dvar_t *g_playerTrailTime;
dvar_t *g_dumpAnims;
dvar_t *g_dumpAnimsCommands;
dvar_t *ai_disableSpawn;
dvar_t *g_accuracyStanceProneMod;
dvar_t *g_accuracyStanceCrouchMod;
dvar_t *g_changelevel_time;
dvar_t *g_debugLocDamage;
dvar_t *g_friendlyNameDist;
dvar_t *g_friendlyfireDist;
dvar_t *g_friendlyfireUseDist;
dvar_t *g_friendlyfireUseTime;
dvar_t *player_meleeRange;
dvar_t *player_meleeWidth;
dvar_t *player_meleeHeight;
dvar_t *g_earthquakeEnable;

/*
============
G_RegisterServerDemoDvars
============
*/
static void G_RegisterServerDemoDvars()
{
	Dvar_RegisterString( "gamename", "main", DVAR_USERINFO | DVAR_SERVERINFO | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	Dvar_RegisterString( "gamedate", BUILD_DATE, DVAR_USERINFO | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	Dvar_RegisterString( "sv_mapname", "", DVAR_USERINFO | DVAR_SERVERINFO | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	Dvar_RegisterString( "ui_campaign", "american", DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	cg_hudCompassMaxRange = Dvar_RegisterFloat( "cg_hudCompassMaxRange", 1500, 0, FLT_MAX, DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	g_gameskill = Dvar_RegisterInt( "g_gameskill", 1, 0, 3, DVAR_USERINFO | DVAR_SERVERINFO | DVAR_LATCH | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	g_reloading = Dvar_RegisterInt( "g_reloading", 0, 0, 4, DVAR_ROM | DVAR_CHANGEABLE_RESET );
	g_player_maxhealth = Dvar_RegisterInt( "g_player_maxhealth", 500, 10, 2000, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	g_player_deathInvulnerableTime = Dvar_RegisterInt( "player_deathInvulnerableTime", 1000, 0, INT_MAX, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );

	SV_SetValuesFromSkill();

	g_speed = Dvar_RegisterInt( "g_speed", 190, INT_MIN, INT_MAX, DVAR_USERINFO | DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	g_gravity = Dvar_RegisterFloat( "g_gravity", 800, 1, FLT_MAX, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	g_knockback = Dvar_RegisterFloat( "g_knockback", 1000, -FLT_MAX, FLT_MAX, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	g_weaponAmmoPools = Dvar_RegisterBool( "g_weaponAmmoPools", false, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	g_ai = Dvar_RegisterBool( "g_ai", true, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_spawnai = Dvar_RegisterBool( "g_spawnai", true, DVAR_USERINFO | DVAR_LATCH | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_corpseCount = Dvar_RegisterInt( "ai_corpseCount", 5, 0, 64, DVAR_ARCHIVE | DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	ai_noDodge = Dvar_RegisterBool( "ai_noDodge", false, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_playerNearAccuracy = Dvar_RegisterFloat( "ai_playerNearAccuracy", 0.5f, 0, 1, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	ai_playerNearRange = Dvar_RegisterFloat( "ai_playerNearRange", 800, 0, FLT_MAX, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	ai_playerFarAccuracy = Dvar_RegisterFloat( "ai_playerFarAccuracy", 0.1f, 0, 1, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	ai_playerFarRange = Dvar_RegisterFloat( "ai_playerFarRange", 2000, 0, FLT_MAX, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	g_playerTrailTime = Dvar_RegisterInt( "g_playerTrailTime", 500, 0, INT_MAX, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_accuracyStanceProneMod = Dvar_RegisterFloat( "g_accuracyStanceProneMod", 0.5f, 0, 1, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_accuracyStanceCrouchMod = Dvar_RegisterFloat( "g_accuracyStanceCrouchMod", 0.75f, 0, 1, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_disableSpawn = Dvar_RegisterBool( "ai_disableSpawn", false, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_changelevel_time = Dvar_RegisterFloat( "g_changelevel_time", 4, 0, FLT_MAX, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	g_debugLocDamage = Dvar_RegisterBool( "g_debugLocDamage", false, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_friendlyNameDist = Dvar_RegisterFloat( "g_friendlyNameDist", 15000, 0, 15000, DVAR_USERINFO | DVAR_CHEAT | DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	g_friendlyfireDist = Dvar_RegisterFloat( "g_friendlyfireDist", 128, 0, 15000, DVAR_USERINFO | DVAR_CHEAT | DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	g_friendlyfireUseDist = Dvar_RegisterFloat( "g_friendlyfireUseDist", 256, 0, FLT_MAX, DVAR_USERINFO | DVAR_CHEAT | DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	g_friendlyfireUseTime = Dvar_RegisterInt( "g_friendlyfireUseTime", 500, 0, INT_MAX, DVAR_USERINFO | DVAR_CHEAT | DVAR_SAVED | DVAR_CHANGEABLE_RESET );
	player_meleeRange = Dvar_RegisterFloat( "player_meleeRange", 64, 0, 1000, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	player_meleeWidth = Dvar_RegisterFloat( "player_meleeWidth", 10, 0, 1000, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	player_meleeHeight = Dvar_RegisterFloat( "player_meleeHeight", 10, 0, 1000, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_useholdtime = Dvar_RegisterInt( "g_useholdtime", 0, 0, INT_MAX, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	ai_vsPlayerUseAccuGraphOnly = Dvar_RegisterBool( "ai_vsPlayerUseAccuGraphOnly", true, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	player_deathInvulnerableTime = Dvar_RegisterInt( "player_deathInvulnerableTime", 1000, 0, INT_MAX, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	player_deathInvulnerableToMelee = Dvar_RegisterBool( "player_deathInvulnerableToMelee", true, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	Dvar_RegisterBool( "cg_drawHUD", true, DVAR_SAVED | DVAR_CHANGEABLE_RESET );

	BG_RegisterDvars();
}

static const char *moveOrientModeStrings[] =
{
	"invalid",
	"dont_change",
	"motion",
	"enemy",
	"enemy_or_motion",
	"enemy_or_motion_sidestep",
	"goal"
};

entityHandler_t entityHandlers[26] =
{
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, Actor_Touch, NULL, Actor_Pain, Actor_Die, Actor_EntInfo, actor_controller, 0, 0 },
	{ Actor_Think, NULL, NULL, Actor_Touch, NULL, Actor_Pain, Actor_Die, Actor_EntInfo, actor_controller, 0, 0 },
	{ Actor_CorpseThink, NULL, NULL, NULL, NULL, NULL, NULL, misc_EntInfo, NULL, 0, 0 },
	{ NULL, NULL, NULL, Touch_Multi, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, Touch_FriendlyChain, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, NULL, hurt_use, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, hurt_touch, hurt_use, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, NULL, Use_trigger_damage, Pain_trigger_damage, Die_trigger_damage, NULL, NULL, 0, 0 },
	{ Scr_Vehicle_Init, NULL, NULL, Scr_Vehicle_Touch, Scr_Vehicle_Use, Scr_Vehicle_Pain, Scr_Vehicle_Die, misc_EntInfo, Scr_Vehicle_Controller, 0, 0 },
	{ Scr_Vehicle_Think, NULL, NULL, Scr_Vehicle_Touch, Scr_Vehicle_Use, Scr_Vehicle_Pain, Scr_Vehicle_Die, misc_EntInfo, Scr_Vehicle_Controller, 0, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, misc_EntInfo, NULL, 0, 0 },
	{ NULL, Reached_ScriptMover, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, Reached_ScriptMover, NULL, NULL, NULL, NULL, NULL, misc_EntInfo, NULL, 0, 0 },
	{ G_ExplodeMissile, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 3, 4 },
	{ G_ExplodeMissile, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 5, 6 },
	{ G_FinishSetupSpawnPoint, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, Client_Touch, NULL, NULL, player_die, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, Client_Touch, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, NULL, NULL, HeadHitEnt_Pain, HeadHitEnt_Die, NULL, NULL, 0, 0 },
	{ turret_think_init, NULL, NULL, NULL, turret_use, NULL, NULL, misc_EntInfo, turret_controller, 0, 0 },
	{ turret_think, NULL, NULL, NULL, turret_use, NULL, NULL, misc_EntInfo, turret_controller, 0, 0 },
	{ NULL, NULL, NULL, Touch_Item_Auto, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ FinishSpawningItem, NULL, NULL, Touch_Item_Auto, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, Touch_Item_Auto, NULL, NULL, NULL, NULL, NULL, 0, 0 },
	{ NULL, NULL, NULL, NULL, use_trigger_use, NULL, NULL, NULL, NULL, 0, 0 },
};

/*
============
G_RegisterDebugDvars
============
*/
static void G_RegisterDebugDvars()
{
	g_cheats = Dvar_RegisterBool( "sv_cheats", false, DVAR_CHANGEABLE_RESET );
	g_debugDamage = Dvar_RegisterBool( "g_debugDamage", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_debugBullets = Dvar_RegisterInt( "g_debugBullets", 0, -3, 6, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_vehicleDrawPath = Dvar_RegisterString( "g_vehicleDrawPath", "", DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_vehicleDebug = Dvar_RegisterBool( "g_vehicleDebug", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_vehicleTexScrollScale = Dvar_RegisterFloat( "g_vehicleTexScrollScale", 0, 0, FLT_MAX, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_listEntity = Dvar_RegisterBool( "g_listEntity", false, DVAR_CHANGEABLE_RESET );
	g_entinfo = Dvar_RegisterEnum( "g_entinfo", g_entinfoNames, 0, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_entinfo_maxdist = Dvar_RegisterFloat( "g_entinfo_maxdist", 2048, 0, FLT_MAX, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_entinfo_scale = Dvar_RegisterFloat( "g_entinfo_scale", 1, 0, 10, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_entinfo_AIOnly = Dvar_RegisterBool( "g_entinfo_aionly", false, DVAR_ARCHIVE | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_drawEntBBoxes = Dvar_RegisterInt( "g_drawEntBBoxes", 0, 0, 4, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_drawGrenadeHints = Dvar_RegisterInt( "g_drawGrenadeHints", 0, 0, INT_MAX, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_deathDelay = Dvar_RegisterInt( "g_deathDelay", 3000, 0, INT_MAX, DVAR_ARCHIVE | DVAR_CHANGEABLE_RESET );
	ai_showNodes = Dvar_RegisterInt( "ai_showNodes", 0, 0, 4, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showNodesDist = Dvar_RegisterFloat( "ai_showNodesDist", 384, 0, FLT_MAX, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showNearestNode = Dvar_RegisterInt( "ai_showNearestNode", 0, 0, 64, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showFriendlyChains = Dvar_RegisterInt( "ai_showFriendlyChains", 0, 0, 2, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showVisData = Dvar_RegisterInt( "ai_showVisData", 0, 0, 2, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showVisDataDist = Dvar_RegisterFloat( "ai_showVisDataDist", 1000, 0, FLT_MAX, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugCoverEntityNum = Dvar_RegisterInt( "ai_debugCoverEntityNum", -1, -1, ENTITYNUM_NONE, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showBadPlaces = Dvar_RegisterBool( "ai_showBadPlaces", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showDodge = Dvar_RegisterBool( "ai_showDodge", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugMayMove = Dvar_RegisterBool( "ai_debugMayMove", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showPotentialThreatDir = Dvar_RegisterBool( "ai_showPotentialThreatDir", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_moveOrientMode = Dvar_RegisterEnum( "ai_moveOrientMode", moveOrientModeStrings, 0, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showPaths = Dvar_RegisterInt( "ai_showPaths", 0, 0, 2, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugFindPath = Dvar_RegisterInt( "ai_debugFindPath", 0, 0, 5, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugFindPathDirect = Dvar_RegisterBool( "ai_debugFindPathDirect", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugFindPathWidth = Dvar_RegisterFloat( "ai_debugFindPathWidth", 0, -FLT_MAX, FLT_MAX, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugFindPathLock = Dvar_RegisterBool( "ai_debugFindPathLock", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugAnimDeltas = Dvar_RegisterInt( "ai_debugAnimDeltas", 0, 0, ENTITYNUM_NONE, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugGrenadeFailSafe = Dvar_RegisterBool( "ai_debugGrenadeFailSafe", false, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugGrenadeHintArc = Dvar_RegisterFloat( "ai_debugGrenadeHintArc", 150, 0, 180, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_ShowCanshootChecks = Dvar_RegisterBool( "ai_ShowCanshootChecks", false, DVAR_ARCHIVE | DVAR_CHANGEABLE_RESET );
	ai_debugThreat = Dvar_RegisterInt( "ai_debugThreat", 0, 0, ENTITYNUM_NONE, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_badPathSpam = Dvar_RegisterBool( "ai_badPathSpam", false, DVAR_ARCHIVE | DVAR_CHANGEABLE_RESET );
	ai_debugCoverSelection = Dvar_RegisterBool( "ai_debugCoverSelection", false, DVAR_ARCHIVE | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showClaimedNode = Dvar_RegisterBool( "ai_showClaimedNode", false, DVAR_ARCHIVE | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugThreatSelection = Dvar_RegisterBool( "ai_debugThreatSelection", false, DVAR_ARCHIVE | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_showRegion = Dvar_RegisterBool( "ai_showRegion", false, DVAR_ARCHIVE | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugCoverNode = Dvar_RegisterInt( "ai_debugCoverNode", 0, 0, 100000, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	ai_debugEntIndex = Dvar_RegisterInt( "ai_debugEntIndex", -1, -1, ENTITYNUM_NONE, DVAR_CHANGEABLE_RESET );
	g_NoScriptSpam = Dvar_RegisterBool( "g_no_script_spam", false, DVAR_CHANGEABLE_RESET );
	g_connectpaths = Dvar_RegisterInt( "g_connectpaths", 0, 0, 2, DVAR_CHANGEABLE_RESET );
	g_dumpAnims = Dvar_RegisterInt( "g_dumpAnims", -1, -1, ENTITYNUM_NONE, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_dumpAnimsCommands = Dvar_RegisterInt( "g_dumpAnimsCommands", -1, -1, ENTITYNUM_NONE, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
	g_earthquakeEnable = Dvar_RegisterBool( "g_earthquakeEnable", true, DVAR_CHEAT | DVAR_CHANGEABLE_RESET );
}

/*
============
G_GetServerSnapTime
============
*/
int G_GetServerSnapTime()
{
	return level.snapTime;
}

/*
============
G_GetTime
============
*/
int G_GetTime()
{
	return level.time;
}

/*
============
G_GetSpecialIndex
============
*/
int G_GetSpecialIndex( int entnum )
{
	return level.specialIndex[entnum];
}

/*
============
G_RegisterDvars
============
*/
void G_RegisterDvars()
{
	G_RegisterServerDemoDvars();
	G_RegisterDebugDvars();
}

/*
============
G_InitDvars
============
*/
static void G_InitDvars()
{
	G_RegisterDvars();
	Dvar_ResetDvars( DVAR_SAVED, DVAR_SOURCE_INTERNAL );
	legacyHacks->cl_stance = 0;
}

/*
============
G_FreeEntities
============
*/
void G_FreeEntities()
{
	int i;
	gentity_t *e;

	for ( i = 0, e = g_entities; i < level.num_entities; i++, e++ )
	{
		if ( e->r.inuse )
		{
			G_FreeEntity( e );
		}
	}

	if ( g_entities[ENTITYNUM_WORLD].r.inuse )
	{
		G_FreeEntity( &g_entities[ENTITYNUM_WORLD] );
	}

	level.num_entities = 0;
	level.firstFreeEnt = NULL;
	level.lastFreeEnt = NULL;

	if ( g_scr_data.actorBackupXAnimTree )
	{
		XAnimClearTree( g_scr_data.actorBackupXAnimTree );
	}
}

/*
============
Hunk_AllocActorXAnimServer
============
*/
static void *Hunk_AllocActorXAnimServer( int size )
{
	return Hunk_AllocLowInternal( size );
}

/*
============
G_LoadAnimTreeInstances
============
*/
static void G_LoadAnimTreeInstances()
{
	int i;
	XAnim_s *anims;

	anims = g_scr_data.generic_human.tree.anims;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		g_scr_data.actorXAnimTrees[i] = XAnimCreateTree( anims, Hunk_AllocActorXAnimServer );
	}

	g_scr_data.actorBackupXAnimTree = XAnimCreateTree( anims, Hunk_AllocActorXAnimServer );

	for ( i = 0; i < MAX_ACTOR_CORPSES; i++ )
	{
		g_scr_data.actorCorpseInfo[i].tree = XAnimCreateTree( anims, Hunk_AllocActorXAnimServer );
		g_scr_data.actorCorpseInfo[i].entnum = -1;
	}

	for ( i = 0; i < ARRAY_COUNT( g_scr_data.actorXAnimClientTrees ); i++ )
	{
		g_scr_data.actorXAnimClientTrees[i] = XAnimCreateTree( anims, Hunk_AllocActorXAnimServer );
	}

	memset( g_scr_data.actorXAnimClientTreesInuse, 0, sizeof( g_scr_data.actorXAnimClientTreesInuse ) );
	g_scr_data.actorFreeClientTree = 0;
}

/*
============
G_FreeAnimTreeInstances
============
*/
static void G_FreeAnimTreeInstances()
{
	int i;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		if ( g_scr_data.actorXAnimTrees[i] )
		{
			XAnimFreeTree( g_scr_data.actorXAnimTrees[i], NULL );
			g_scr_data.actorXAnimTrees[i] = NULL;
		}
	}

	if ( g_scr_data.actorBackupXAnimTree )
	{
		XAnimFreeTree( g_scr_data.actorBackupXAnimTree, NULL );
		g_scr_data.actorBackupXAnimTree = NULL;
	}

	for ( i = 0; i < MAX_ACTOR_CORPSES; i++ )
	{
		if ( g_scr_data.actorCorpseInfo[i].tree )
		{
			XAnimFreeTree( g_scr_data.actorCorpseInfo[i].tree, NULL );
			g_scr_data.actorCorpseInfo[i].tree = NULL;
		}
	}

	for ( i = 0; i < ARRAY_COUNT( g_scr_data.actorXAnimClientTrees ); i++ )
	{
		if ( g_scr_data.actorXAnimClientTrees[i] )
		{
			XAnimFreeTree( g_scr_data.actorXAnimClientTrees[i], NULL );
			g_scr_data.actorXAnimClientTrees[i] = NULL;
		}
	}
}

/*
============
G_UpdateActorCorpses
============
*/
static void G_UpdateActorCorpses()
{
	int i;
	int count;

	count = ai_corpseCount->current.integer;

	if ( count == level.actorCorpseCount )
	{
		return;
	}

	for ( i = count; i < level.actorCorpseCount; i++ )
	{
		if ( g_scr_data.actorCorpseInfo[i].entnum >= 0 )
		{
			G_FreeEntity( &level.gentities[g_scr_data.actorCorpseInfo[i].entnum] );
			g_scr_data.actorCorpseInfo[i].entnum = -1;
		}
	}

	level.actorCorpseCount = count;
}

/*
============
G_ClearLowHunk
============
*/
void G_ClearLowHunk()
{
	if ( level.loading != LOADING_SAVEGAME )
	{
		G_FreeAnimTreeInstances();
	}
	else
	{
		XAnimDisableLeakCheck();
	}

	Mantle_ShutdownAnims();
	GScr_FreeScripts();
	Scr_FreeScripts( 1 );
	SV_FreeWeaponInfoMemory();
	Hunk_ClearToMarkLow( 0 );
}

/*
============
G_DemoPlaying
============
*/
qboolean G_DemoPlaying()
{
	return qfalse;
}

/*
============
Hunk_AllocXAnimServer
============
*/
static void *Hunk_AllocXAnimServer( int size )
{
	return Hunk_AllocLowInternal( size );
}

/*
============
GScr_LoadScriptsAndAnims
============
*/
static void GScr_LoadScriptsAndAnims()
{
	const char *mapname;
	ScriptFunctions functions;
	scr_func_t address[128];

	functions.maxSize = ARRAY_COUNT( address );
	functions.count = 0;
	functions.address = address;

	mapname = Dvar_GetString( "mapname" );
	GScr_LoadScripts( mapname, &functions );

	functions.maxSize = functions.count;
	functions.count = 0;
	GScr_SetScripts( &functions );

	if ( functions.maxSize != functions.count )
	{
		Com_Error( ERR_DROP, "Script function count mismatch" );
	}

	G_LoadAnimTreeInstances();
}

/*
============
G_InitGame
============
*/
void G_InitGame( int randomSeed, qboolean restart, int checksum, qboolean loadScripts, qboolean savegame, SaveGame **save )
{
	int i;
	qboolean useLoadedSourceFiles;
	SaveMemoryAddress saveMark;
	int hunkMark;
	int scr_checksum[3];
	const SaveHeader *header;

	Swap_Init();

	memset( &level, 0, sizeof( level ) );
	level.cachedTagMat.entnum = ENTITYNUM_NONE;
	level.currentEntityThink = -1;
	level.initializing = qtrue;
	g_nextMap[0] = 0;

	G_InitDvars();
	G_ClearAllConfigstrings();
	Dvar_SetInt( g_reloading, 0 );
	Path_Init( restart );

	useLoadedSourceFiles = !loadScripts;
	SaveMemory_CleanupSaveMemory();

	if ( savegame )
	{
		G_PreLoadGame( checksum, &useLoadedSourceFiles, save );
	}
	else
	{
		*save = NULL;
	}

	G_SetupWeaponDef();
	CM_LinkWorld();
	G_srand( randomSeed );

	level.soundAliasFirst = 256;
	level.soundAliasLast = 256;
	level.loading = *save ? LOADING_SAVEGAME : LOADING_LEVEL;

	if ( level.loading == LOADING_SAVEGAME )
	{
		saveMark = SaveMemory_GetCurrentAddress( *save );
		hunkMark = Hunk_SetMarkLow();

		if ( !G_LoadWeapons( *save ) )
		{
			SaveMemory_SetLoadPosition( *save, saveMark );
			Hunk_ClearToMarkLow( hunkMark );
			SV_FreeWeaponInfoMemory();
			G_SetupWeaponDef();

			if ( !G_LoadWeapons( *save ) )
			{
				Com_Error( ERR_DROP, "Failed to load weapons.\n" );
			}
		}
	}

	if ( !useLoadedSourceFiles )
	{
		memset( &g_scr_data, 0, sizeof( g_scr_data ) );
		g_scr_data.actorBackup = (actorBackup_s *)Hunk_AllocLowInternal( sizeof( *g_scr_data.actorBackup ) );
	}

	memset( g_scr_data.actorBackup, 0, sizeof( *g_scr_data.actorBackup ) );
	Mantle_CreateAnims( Hunk_AllocXAnimServer );

	if ( restart )
	{
		G_RestartScrVehicleInfo();
	}
	else
	{
		G_ParseScrVehicleInfo();
	}

	level.actorCorpseCount = ai_corpseCount->current.integer;
	GScr_LoadEntities();

	if ( !useLoadedSourceFiles )
	{
		GScr_LoadScriptsAndAnims();

		if ( *save )
		{
			Scr_GetChecksum( scr_checksum );
			header = SaveMemory_GetHeader( *save );

			if ( scr_checksum[0] != header->scrCheckSum[0] || scr_checksum[1] != header->scrCheckSum[1] || scr_checksum[2] != header->scrCheckSum[2] )
			{
				Com_Error( ERR_DROP, "Save game saved with different script files" );
			}
		}
	}

	GScr_LoadConsts();

	// initialize all entities for this game
	memset( g_entities, 0, sizeof( g_entities ) );
	level.gentities = g_entities;
	g_entities[ENTITYNUM_NONE].flags |= FL_OBSTACLE;

	// initialize all clients for this game
	level.maxclients = 1;
	memset( g_clients, 0, sizeof( g_clients ) );
	level.clients = g_clients;

	level.sentients = g_sentients;
	level.actors = g_actors;
	G_InitSentients();
	G_InitActors();

	// set client fields on player ents
	for ( i = 0; i < level.maxclients; i++ )
	{
		g_entities[i].client = level.clients + i;
	}

	level.num_entities = 1;
	level.firstFreeEnt = NULL;
	level.lastFreeEnt = NULL;

	// let the server system know where the entites are
	SV_LocateGameData( level.gentities, level.num_entities, sizeof( gentity_t ), &level.clients[0].ps, sizeof( level.clients[0] ) );

	G_ParseHitLocDmgTable();
	G_InitVehiclePaths();
	G_InitScrVehicles();
	G_InitTurrets();
	G_SpawnEntitiesFromString();
	G_DropPathnodesToFloor();
	G_DropActorSpawnersToFloor();
	G_SetupVehiclePaths();
	G_SetupScrVehicles();

	level.bRegisterItems = qtrue;
	level.bDrawCompassFriendlies = qtrue;
	level.fFogOpaqueDist = FLT_MAX;
	level.fFogOpaqueDistSqrd = FLT_MAX;

	G_InitObjectives();

	if ( level.loading == LOADING_SAVEGAME )
	{
		G_InitLoadGame( *save );
	}

	Scr_FreeEntityList();
	level.initializing = qfalse;
}

/*
============
G_ShutdownGame
============
*/
void G_ShutdownGame( qboolean clearScripts )
{
	bool bComplete;

	Com_DPrintf( "ShutdownGame:\n" );
	Com_DPrintf( "------------------------------------------------------------\n" );

	if ( !G_LoadErrorCleanup() )
	{
		G_FreeEntities();
		HudElem_DestroyAll();
		Path_Shutdown();
		G_FreeScrVehicles();
	}
	else
	{
		Com_Printf( "G_ShutdownGame: save game failed to load\n" );
	}

	G_FreeVehiclePaths();
	Scr_SetString( &level.cachedTagMat.name, 0 );

	bComplete = !clearScripts || !level.savePersist;
	Scr_ShutdownSystem( 1, bComplete );

	if ( bComplete )
	{
		G_ClearPersistent();
	}

	CL_ClearState();

	if ( clearScripts )
	{
		G_ClearLowHunk();
	}
}

/*
============
G_ChangeLevel
============
*/
static void G_ChangeLevel()
{
	gentity_t *ent;

	ent = G_Find( NULL, FOFS( classname ), scr_const.player );

	if ( ent->health <= 0 || g_reloading->current.integer )
	{
		return;
	}

	if ( level.savePersist )
	{
		G_SavePersistent( g_nextMap );
	}

	SV_GameSendServerCommand( -1, va( "scr_fade 1 %i %i", level.time + 250, level.exitTime + 750 ) );

	if ( level.bMissionSuccess )
	{
		SV_GameSendServerCommand( -1, va( "setchannelvol %d %d %d", SND_CHANNELVOLPRIO_HOLDBREATH,
			G_FindConfigstringIndex( "victoryscreen", 1117, 16, qfalse, NULL ), level.exitTime + 1000 ) );
	}
	else
	{
		SV_GameSendServerCommand( -1, va( "snd_fade 0 %d", level.exitTime + 1000 ) );
	}

	level.reloadDelayTime = level.time + level.exitTime + 1000;
	Dvar_SetInt( g_reloading, 4 );
}

/*
============
G_IsNextMapWaiting
============
*/
bool G_IsNextMapWaiting()
{
	return g_reloading->current.integer == 4;
}

/*
============
G_SetNextMap
============
*/
void G_SetNextMap( const char *mapname )
{
	I_strncpyz( g_nextMap, mapname, sizeof( g_nextMap ) );
}

/*
============
G_LoadNextMap
============
*/
void G_LoadNextMap()
{
	if ( !g_nextMap[0] )
	{
		Cbuf_ExecuteText( EXEC_APPEND, "disconnect\n" );
	}
	else if ( Dvar_GetBool( "sv_cheats" ) )
	{
		Cbuf_ExecuteText( EXEC_APPEND, va( "spdevmap %s\n", g_nextMap ) );
	}
	else
	{
		Cbuf_ExecuteText( EXEC_APPEND, va( "spmap %s\n", g_nextMap ) );
	}
}

/*
============
G_CheckReloadStatus
============
*/
void G_CheckReloadStatus()
{
	if ( level.changelevel )
	{
		level.changelevel = qfalse;
		G_ChangeLevel();
	}

	if ( level.reloadDelayTime && level.reloadDelayTime < level.time )
	{
		level.reloadDelayTime = 0;

		if ( level.bMissionSuccess )
		{
			level.bMissionSuccess = qfalse;

			if ( level.cinematic[0] )
			{
				Cbuf_ExecuteText( EXEC_APPEND, va( "cinematic %s 0\n", level.cinematic ) );
			}
			else
			{
				SV_GameSendServerCommand( -1, "openvictoryscreen" );
			}

			level.cinematic[0] = 0;
		}
		else if ( level.bMissionFailed )
		{
			level.bMissionFailed = qfalse;
			Cbuf_ExecuteText( EXEC_APPEND, "loadgame_continue\n" );
		}
		else
		{
			G_LoadNextMap();
		}
	}

	if ( level.absoluteReloadDelayTime && level.absoluteReloadDelayTime - Sys_Milliseconds() < 0 )
	{
		level.absoluteReloadDelayTime = 0;
		Cbuf_ExecuteText( EXEC_APPEND, "loadgame_continue\n" );
	}
}

/*
============
G_RunThink
============
*/
void G_RunThink( gentity_t *ent )
{
	int thinktime;
	fn_think think;

	thinktime = ent->nextthink;

	if ( thinktime <= 0 )
	{
		return;
	}

	if ( thinktime > level.time )
	{
		return;
	}

	ent->nextthink = 0;
	think = entityHandlers[ent->handler].think;

	if ( !think )
	{
		Com_Error( ERR_DROP, "\x15NULL ent think" );
	}

	think( ent );
}

/*
============
ShowEntityInfo
============
*/
void ShowEntityInfo()
{
	int i;
	gentity_t *ent;
	vec3_t vStart;
	vec3_t vEnd;
	vec3_t vForward;
	trace_t trace;
	static int lastEntTime = 0;

	if ( !g_entinfo->current.integer )
	{
		return;
	}

	CL_GetViewPos( vStart );

	if ( g_entinfo->current.integer == 2 || g_entinfo->current.integer == 3 || g_entinfo->current.integer == 5 )
	{
		CL_GetViewForward( vForward );
		VectorMA( vStart, 16000, vForward, vEnd );
		SV_Trace( &trace, vStart, vec3_origin, vec3_origin, vEnd, 0, CONTENTS_ACTOR, qfalse, NULL, qfalse );

		if ( entityHandlers[g_entities[trace.entityNum].handler].entinfo )
		{
			Dvar_SetInt( ai_debugEntIndex, trace.entityNum );
			lastEntTime = level.time;
		}

		if ( ai_debugEntIndex->current.integer != -1 && lastEntTime + 30000 > level.time )
		{
			ent = &g_entities[ai_debugEntIndex->current.integer];

			if ( !g_entinfo_AIOnly->current.boolean || ent->actor )
			{
				if ( ai_debugCoverEntityNum->current.integer > 0 )
				{
					Dvar_SetInt( ai_debugCoverEntityNum, ent->s.number );
				}

				if ( entityHandlers[ent->handler].entinfo )
				{
					entityHandlers[ent->handler].entinfo( ent, vStart );
				}
			}
		}
	}
	else
	{
		for ( i = 0, ent = g_entities; i < level.num_entities; i++, ent++ )
		{
			if ( !ent->r.inuse || !ent->r.linked )
			{
				continue;
			}

			if ( g_entinfo_AIOnly->current.boolean && !ent->actor )
			{
				continue;
			}

			if ( entityHandlers[ent->handler].entinfo )
			{
				entityHandlers[ent->handler].entinfo( ent, vStart );
			}
		}
	}
}

/*
============
G_DrawEntityBBoxes
============
*/
void G_DrawEntityBBoxes()
{
	int i;
	int j;
	gentity_t *ent;
	vec4_t vColor;
	vec3_t vMins;
	vec3_t vMaxs;

	if ( !g_drawEntBBoxes->current.integer )
	{
		return;
	}

	vColor[0] = 1;
	vColor[1] = 1;
	vColor[2] = 1;
	vColor[3] = 1;

	for ( i = 0, ent = g_entities; i < level.num_entities; i++, ent++ )
	{
		if ( !ent->r.inuse )
		{
			continue;
		}

		if ( g_drawEntBBoxes->current.integer >= 3 && g_drawEntBBoxes->current.integer <= 4 )
		{
			for ( j = 0; j < 3; j++ )
			{
				VectorCopy( ent->r.currentOrigin, vMins );
				VectorCopy( ent->r.currentOrigin, vMaxs );
				vMins[j] -= 4;
				vMaxs[j] += 4;
				G_DebugLine( vMins, vMaxs, vColor, g_drawEntBBoxes->current.integer & 1, 0 );
			}
		}

		G_DebugBox( ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentAngles[YAW], vColor, g_drawEntBBoxes->current.integer & 1, 0 );
	}
}

/*
============
DebugDumpAnims
============
*/
static void DebugDumpAnims()
{
	if ( g_dumpAnims->current.integer >= 0 )
	{
		Com_Printf( "server:\n" );
		SV_DObjDisplayAnim( &level.gentities[g_dumpAnims->current.integer] );
	}
}

/*
============
G_LoadLevel
============
*/
void G_LoadLevel()
{
	level.initializing = qtrue;
	Scr_InitSystem( 1 );
	Scr_SetLoading( 1 );
	Scr_AllocGameVariable();

	ClientBegin( 0 );
	G_LoadPersistent();
	G_ClearPersistent();
	G_LoadStructs();
	Actor_FinishSpawningAll();
	Path_AutoDisconnectPaths();
	Scr_LoadLevel();

	G_RunFrame( SV_FRAME_DO_ALL, 0 );
	Scr_SetLoading( 0 );
	level.initializing = qfalse;
	G_SendClientMessages();
}

/*
============
G_CheckLoadGame
============
*/
void G_CheckLoadGame( int checksum, SaveGame *save )
{
	if ( level.loading == LOADING_SAVEGAME )
	{
		SV_ClearPendingSaves();
		G_LoadGame( checksum, save );
	}

	SV_GameSendServerCommand( -1, "snd_fade 1 0" );
	SV_GameSendServerCommand( -1, "scr_fade 0 0 0" );
	SV_GameSendServerCommand( -1, "clear_blur" );
	SV_GameSendServerCommand( -1, "time_slow 0 1 1" );
	SV_GameSendServerCommand( -1, "closedeadscreen" );
	Dvar_SetInt( g_reloading, 0 );
	level.loading = LOADING_DONE;
}

/*
============
G_XAnimUpdateEnt
============
*/
void G_XAnimUpdateEnt( gentity_t *ent )
{
	while ( ent->r.inuse && !( ent->flags & FL_NO_AUTO_ANIM_UPDATE ) && G_DObjUpdateServerTime( ent, qtrue ) )
	{
		Scr_RunCurrentThreads();
	}
}

/*
============
G_RunFrameForEntityInternal
============
*/
static void G_RunFrameForEntityInternal( gentity_t *ent )
{
	// clear events that are too old
	if ( ent->r.eventTime && level.time - ent->r.eventTime > 200 )
	{
		if ( ent->r.eventType & 1 )
		{
			// tempEntities or dropped items completely go away after their event
			G_FreeEntity( ent );
			return;
		}

		if ( ent->r.eventType & 2 )
		{
			// items that will respawn will hide themselves after their pickup event
			ent->r.eventType &= ~2;
			SV_UnlinkEntity( ent );
		}

		ent->r.eventTime = 0;
	}

	if ( ent->s.eType == ET_MISSILE )
	{
		G_RunMissile( ent );
		return;
	}

	if ( ent->s.eType == ET_ITEM )
	{
		if ( ent->tagInfo )
		{
			G_GeneralLink( ent );
			G_RunThink( ent );
			return;
		}

		G_RunItem( ent );
		return;
	}

	if ( ent->physicsObject )
	{
		G_RunItem( ent );
		return;
	}

	if ( ent->s.eType == ET_SCRIPTMOVER )
	{
		G_RunMover( ent );
		return;
	}

	if ( ent->client )
	{
		return;
	}

	if ( ent->s.eType == ET_GENERAL && ent->tagInfo )
	{
		G_GeneralLink( ent );
	}

	G_RunThink( ent );
}

/*
============
G_RunFrameForEntity
============
*/
static void G_RunFrameForEntity( gentity_t *ent )
{
	int duration;

	if ( ent->processedFrame == level.framenum )
	{
		return;
	}

	ent->processedFrame = level.framenum;

	if ( ent->snd_wait.notifyString )
	{
		duration = ent->snd_wait.duration;

		if ( duration < 0 )
		{
			duration = 5000;
		}

		if ( level.time - ent->snd_wait.basetime - duration >= 0 )
		{
			Scr_Notify( ent, ent->snd_wait.notifyString, 0 );
			Scr_SetString( &ent->snd_wait.notifyString, 0 );
		}
	}

	// check EF_NODRAW status for non-clients
	if ( !ent->client )
	{
		if ( ent->flags & FL_NODRAW )
		{
			ent->s.eFlags |= EF_NODRAW;
		}
		else
		{
			ent->s.eFlags &= ~EF_NODRAW;
		}
	}

	if ( ent->sentient && ent->sentient->eTeam == TEAM_AXIS )
	{
		ent->s.eFlags |= 0x10;
	}

	G_RunFrameForEntityInternal( ent );

	if ( g_debugLocDamage->current.boolean && SV_DObjExists( ent ) )
	{
		G_DObjCalcPose( ent );
		SV_XModelDebugBoxes( ent );
	}
}

/*
============
G_RunPreFrame
============
*/
void G_RunPreFrame()
{
	level.framenum++;
	level.previousTime = level.time;
	level.time += 50;
	level.runFrameState = 0;
}

// The original names of the next functions are unknown.
static qboolean G_FrameTimeUsed( ServerFrameExtent extent, int timeCap )
{
	return extent != SV_FRAME_DO_ALL && (int)Sys_Rdtsc() - timeCap >= 0;
}

static void G_NextFrameState()
{
	level.runFrameState++;
}

static bool G_NextFrameStateTimeUsed( ServerFrameExtent extent, int timeCap )
{
	G_NextFrameState();
	if ( G_FrameTimeUsed( extent, timeCap ) )
		return true;
	return false;
}

/*
============
G_RunFrame

Advances the world. With SV_FRAME_DO_SMOOTHING it stops when the time is used
and goes on from level.runFrameState at the next call.
============
*/
ServerFrameSmoothStatus G_RunFrame( ServerFrameExtent extent, int timeCap )
{
	int i;
	int entnum;
	gentity_t *ent;
	gentity_t *other;
	gentity_t *vehEnt;
	trigger_info_t *trigger_info;
	const char *pathsError;
	qboolean bMoreTriggered;

	if ( !level.runFrameState )
	{
		level.runFrameState = 1;
	}

	switch ( level.runFrameState )
	{
	case 1:
		G_UpdatePlayer( level.gentities );
		G_UpdatePlayerTriggers( level.gentities );
		G_CheckReloadStatus();

		pathsError = G_PathsError();
		if ( pathsError && !( level.framenum % 100 ) && g_spawnai->current.boolean )
		{
			Com_Printf( pathsError );
		}

		level.currentIndex = 1;

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 2:
		for ( ent = &g_entities[level.currentIndex]; level.currentIndex < level.num_entities; ent++ )
		{
			if ( !ent->r.inuse )
			{
				level.currentIndex++;
				continue;
			}

			SV_DObjInitServerTime( ent, 0.05f );
			level.currentIndex++;

			if ( G_FrameTimeUsed( extent, timeCap ) )
			{
				return SV_FRAME_SMOOTH_MORE;
			}
		}

		memset( level.entTriggerIndex, 0, sizeof( level.entTriggerIndex ) );
		level.triggerIndex = 0;
		Com_Memcpy( level.currentTriggerList, level.pendingTriggerList, level.pendingTriggerListSize * sizeof( level.pendingTriggerList[0] ) );
		level.currentTriggerListSize = level.pendingTriggerListSize;
		level.pendingTriggerListSize = 0;

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 3:
		while ( 1 )
		{
			bMoreTriggered = qfalse;
			level.triggerIndex++;

			for ( i = 0; i < level.currentTriggerListSize; i++ )
			{
				trigger_info = &level.currentTriggerList[i];
				entnum = trigger_info->entnum;
				ent = &g_entities[entnum];

				if ( ent->s.useCount == trigger_info->useCount )
				{
					other = &g_entities[trigger_info->otherEntnum];

					if ( other->s.useCount == trigger_info->otherUseCount )
					{
						if ( level.entTriggerIndex[entnum] == level.triggerIndex )
						{
							bMoreTriggered = qtrue;
							continue;
						}

						level.entTriggerIndex[entnum] = level.triggerIndex;
						Scr_AddEntity( other );
						Scr_Notify( ent, scr_const.trigger, 1 );
					}
				}

				level.currentTriggerListSize--;
				i--;
				*trigger_info = level.currentTriggerList[level.currentTriggerListSize];
			}

			Scr_RunCurrentThreads();

			if ( !bMoreTriggered )
			{
				break;
			}

			if ( G_FrameTimeUsed( extent, timeCap ) )
			{
				return SV_FRAME_SMOOTH_MORE;
			}
		}

		level.currentIndex = 1;

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 4:
		for ( ent = &g_entities[level.currentIndex]; level.currentIndex < level.num_entities; level.currentIndex++, ent++ )
		{
			while ( ent->r.inuse && !( ent->flags & FL_NO_AUTO_ANIM_UPDATE ) && G_DObjUpdateServerTime( ent, qtrue ) )
			{
				Scr_RunCurrentThreads();

				if ( G_FrameTimeUsed( extent, timeCap ) )
				{
					return SV_FRAME_SMOOTH_MORE;
				}
			}
		}

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 5:
		Scr_IncTime();

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 6:
		Path_RunBadPlaces();

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 7:
		G_UpdatePlayer( level.gentities );
		vehEnt = G_GetPlayerVehicle( level.gentities );

		if ( vehEnt )
		{
			G_RunFrameForEntity( vehEnt );
		}

		level.currentEntityThink = 0;

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}

	case 8:
		for ( ent = &g_entities[level.currentEntityThink]; level.currentEntityThink < level.num_entities; ent++ )
		{
			if ( !ent->r.inuse )
			{
				level.currentEntityThink++;
				continue;
			}

			if ( ent->tagInfo )
			{
				G_RunFrameForEntity( ent->tagInfo->parent );
			}

			G_RunFrameForEntity( ent );
			level.currentEntityThink++;

			if ( G_FrameTimeUsed( extent, timeCap ) )
			{
				return SV_FRAME_SMOOTH_MORE;
			}
		}

		level.currentEntityThink = -1;

		if ( G_NextFrameStateTimeUsed( extent, timeCap ) )
		{
			return SV_FRAME_SMOOTH_MORE;
		}
	}

	if ( extent != SV_FRAME_DO_ALL )
	{
		return SV_FRAME_SMOOTH_DONE;
	}

	if ( level.actorPredictDepth )
	{
		Com_Error( ERR_DROP, "\x15unmatching beginPrediction and endPrediction calls in script" );
	}

	// perform final fixups on the players
	for ( i = 0, ent = g_entities; i < level.maxclients; i++, ent++ )
	{
		if ( ent->r.inuse )
		{
			HudElem_UpdateClient( ent->client );
			ClientEndFrame( ent );
		}
	}

	G_UpdateActorCorpses();
	Path_DrawDebug();
	G_DrawVehiclePaths();
	G_DrawEntityBBoxes();

	if ( g_listEntity->current.boolean )
	{
		for ( i = 0; i < MAX_GENTITIES; i++ )
		{
			Com_Printf( "%4i: %s\n", i, SL_ConvertToString( g_entities[i].classname ) );
		}

		Dvar_SetBool( g_listEntity, false );
	}

	ShowEntityInfo();
	DebugDumpAnims();

	return SV_FRAME_SMOOTH_DONE;
}

/*
============
G_SendClientMessages
============
*/
void G_SendClientMessages()
{
	int i;
	actor_t *actor;
	corpseInfo_t *corpseInfo;
	scr_vehicle_t *veh;

	level.snapTime = level.time;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		actor = &level.actors[i];

		if ( !actor->inuse )
		{
			continue;
		}

		level.specialIndex[actor->ent->s.number] = i;
		level.actor_prone_info[i] = actor->ProneInfo;
		level.actorOnCompass[i] = G_GetActorFriendlyIndex( actor->ent->s.number ) != -1;
		level.actorTeam[i] = actor->sentient->eTeam;
	}

	for ( i = 0; i < MAX_ACTOR_CORPSES; i++ )
	{
		corpseInfo = &g_scr_data.actorCorpseInfo[i];

		if ( corpseInfo->entnum < 0 )
		{
			continue;
		}

		level.specialIndex[corpseInfo->entnum] = i + MAX_ACTORS;
		level.actor_prone_info[i + MAX_ACTORS] = corpseInfo->proneInfo;
	}

	for ( i = 0; i < (int)ARRAY_COUNT( level.tankOnCompass ); i++ )
	{
		veh = &level.vehicles[i];

		if ( veh->entNum == ENTITYNUM_NONE )
		{
			continue;
		}

		level.specialIndex[veh->entNum] = i;
		level.tankOnCompass[i] = G_GetTankIndex( veh->entNum ) != -1;
	}

	if ( level.bRegisterItems )
	{
		SaveRegisteredItems();
	}
}

/*
============
G_ArchiveSpecialEntityInfo
============
*/
void G_ArchiveSpecialEntityInfo( const entityState_t *es, MemoryFile *memFile )
{
	int i;

	MemFile_ArchiveByte( memFile, (unsigned char *)&level.specialIndex[es->number] );
	i = level.specialIndex[es->number];

	switch ( es->eType )
	{
	case ET_ACTOR:
		memFile->archiveProc( memFile, sizeof( level.actor_prone_info[i] ), &level.actor_prone_info[i] );
		MemFile_ArchiveByte( memFile, (unsigned char *)&level.actorOnCompass[i] );
		MemFile_ArchiveByte( memFile, (unsigned char *)&level.actorTeam[i] );
		break;

	case ET_ACTOR_CORPSE:
		memFile->archiveProc( memFile, sizeof( level.actor_prone_info[i] ), &level.actor_prone_info[i] );
		break;

	case ET_VEHICLE:
		MemFile_ArchiveByte( memFile, (unsigned char *)&level.tankOnCompass[i] );
		break;
	}
}

/*
============
G_TraceCapsule
============
*/
void G_TraceCapsule( trace_t *results, const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum, int contentmask )
{
	SV_Trace( results, start, mins, maxs, end, passEntityNum, contentmask, qfalse, NULL, qfalse );
}

/*
============
G_TraceCapsuleComplete
============
*/
int G_TraceCapsuleComplete( const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum, int contentmask )
{
	return SV_TracePassed( start, mins, maxs, end, passEntityNum, ENTITYNUM_NONE, contentmask, qfalse, qfalse );
}

/*
============
G_LocationalTrace
============
*/
void G_LocationalTrace( trace_t *results, const float *start, const float *end, int passEntityNum, int contentmask, unsigned char *priorityMap )
{
	SV_Trace( results, start, vec3_origin, vec3_origin, end, passEntityNum, contentmask, qtrue, priorityMap, qtrue );
}

/*
============
G_LocationalTracePassed
============
*/
int G_LocationalTracePassed( const float *start, const float *end, int passEntityNum, int contentmask )
{
	return SV_TracePassed( start, vec3_origin, vec3_origin, end, passEntityNum, ENTITYNUM_NONE, contentmask, qtrue, qtrue );
}

/*
============
G_SightTrace
============
*/
void G_SightTrace( int *hitNum, const float *start, const float *end, int passEntityNum, int contentmask )
{
	SV_SightTrace( hitNum, start, vec3_origin, vec3_origin, end, passEntityNum, ENTITYNUM_NONE, contentmask );
}

/*
============
G_AddDebugString
============
*/
void G_AddDebugString( const float *xyz, const float *color, float scale, const char *pszText )
{
	CL_AddDebugString( xyz, color, scale, pszText, qtrue, 1 );
}

/*
============
G_AddDebugStringWithDuration
============
*/
void G_AddDebugStringWithDuration( const float *xyz, const float *color, float scale, const char *pszText, int duration )
{
	CL_AddDebugString( xyz, color, scale, pszText, qtrue, duration );
}
