#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../server/server.h"

static const char *g_HitLocNames[] =
{
	"none",
	"helmet",
	"head",
	"neck",
	"torso_upper",
	"torso_lower",
	"right_arm_upper",
	"left_arm_upper",
	"right_arm_lower",
	"left_arm_lower",
	"right_hand",
	"left_hand",
	"right_leg_upper",
	"left_leg_upper",
	"right_leg_lower",
	"left_leg_lower",
	"right_foot",
	"left_foot",
	"gun",
};

// hit location priorities for G_LocationalTrace
unsigned char bulletPriorityMap[] = { 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0 };
unsigned char riflePriorityMap[] = { 1, 9, 9, 9, 8, 7, 6, 6, 6, 6, 5, 5, 4, 4, 4, 4, 3, 3, 0 };

float g_fHitLocDamageMult[HITLOC_NUM];
static unsigned short g_HitLocConstNames[HITLOC_NUM];
// Unused; original name unknown.
int marker_g_combat, gcUnref22;

#define CONTENTS_RADIUS_DAMAGE_EXEMPT 0x405c0008
#define MASK_CAN_RADIUS_DAMAGE 0x802891

/*
============
G_HitLocStrcpy
============
*/
void G_HitLocStrcpy( unsigned char *pMember, const char *pszKeyValue )
{
	strcpy((char *)pMember, pszKeyValue);
}

/*
==================
G_ParseHitLocDmgTable
==================
*/
void G_ParseHitLocDmgTable()
{
	int i;
	const char *filename;
	const char *ident;
	int n;
	cspField_t pFieldList[HITLOC_NUM];
	char loadBuffer[8192];
	int len;
	fileHandle_t f;

	filename = "info/ai_lochit_dmgtable";
	ident = "LOCDMGTABLE";
	n = strlen(ident);

	for ( i = 0; i < HITLOC_NUM; i++ )
	{
		g_fHitLocDamageMult[i] = 1.0f;

		pFieldList[i].szName = g_HitLocNames[i];
		pFieldList[i].iOffset = i * sizeof( float );
		pFieldList[i].iFieldType = CSPFT_FLOAT;

		g_HitLocConstNames[i] = Scr_AllocString(g_HitLocNames[i], 1);
	}

	// the gun itself takes no damage
	g_fHitLocDamageMult[HITLOC_GUN] = 0.0f;

	len = FS_FOpenFileByMode(filename, &f, FS_READ);

	if ( len < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Could not load hitloc damage table %s\n", filename);
	}

	FS_Read(loadBuffer, n, f);
	loadBuffer[n] = 0;

	if ( strncmp(loadBuffer, ident, n) )
	{
		Com_Error(ERR_DROP, "\x15" "\"%s\" does not appear to be a hitloc damage table\n", filename);
	}

	if ( len - n >= (int)sizeof(loadBuffer) )
	{
		Com_Error(ERR_DROP, "\x15" "\"%s\" Is too long of a hitloc damage table to parse\n", filename);
	}

	FS_Read(loadBuffer, len - n, f);
	loadBuffer[len - n] = 0;
	FS_FCloseFile(f);

	if ( !Info_Validate(loadBuffer) )
	{
		Com_Error(ERR_DROP, "\x15" "\"%s\" is not a valid hitloc damage table\n", filename);
	}

	if ( !ParseConfigStringToStruct((unsigned char *)g_fHitLocDamageMult, pFieldList, HITLOC_NUM, loadBuffer, 0, NULL, G_HitLocStrcpy) )
	{
		Com_Error(ERR_DROP, "\x15" "Error parsing hitloc damage table %s\n", filename);
	}
}

const char *modNames[] =
{
	"MOD_UNKNOWN",
	"MOD_PISTOL_BULLET",
	"MOD_RIFLE_BULLET",
	"MOD_GRENADE",
	"MOD_GRENADE_SPLASH",
	"MOD_PROJECTILE",
	"MOD_PROJECTILE_SPLASH",
	"MOD_MELEE",
	"MOD_HEAD_SHOT",
	"MOD_CRUSH",
	"MOD_TELEFRAG",
	"MOD_FALLING",
	"MOD_SUICIDE",
	"MOD_TRIGGER_HURT",
	"MOD_EXPLOSIVE",
};

/*
==================
TossClientItems
==================
*/
void TossClientItems( gentity_t *self )
{
	const gitem_t *item;
	vec3_t forward;
	int weapon;
	gentity_t *drop;

	weapon = self->s.weapon;
	AngleVectors(self->r.currentAngles, forward, NULL, NULL);

	if ( self->client->ps.weaponstate == WEAPON_DROPPING )
	{
		weapon = self->client->pers.cmd.weapon;
	}

	if ( !(self->client->ps.weapons[weapon >> 5] & (1 << (weapon & 31))) )
	{
		return;
	}

	if ( weapon <= 0 || weapon > BG_GetNumWeapons() )
	{
		return;
	}

	if ( !self->client->ps.ammo[BG_AmmoForWeapon(weapon)] )
	{
		return;
	}

	item = BG_FindItemForWeapon(weapon);

	if ( !(self->client->ps.eFlags & (EF_TURRET_PRONE | EF_TURRET_DUCK)) )
	{
		drop = Drop_Item(self, item, 0.0f, 0);
		if ( drop )
		{
			drop->nextthink = 0;
		}
	}
}

/*
==================
LookAtKiller
==================
*/
void LookAtKiller( gentity_t *self, gentity_t *inflictor, gentity_t *attacker )
{
	vec3_t dir;

	if ( attacker && attacker != self )
	{
		VectorSubtract(attacker->r.currentOrigin, self->r.currentOrigin, dir);
	}
	else if ( inflictor && inflictor != self )
	{
		VectorSubtract(inflictor->r.currentOrigin, self->r.currentOrigin, dir);
	}
	else
	{
		self->client->ps.stats[STAT_DEAD_YAW] = (int)self->r.currentAngles[YAW];
		return;
	}

	self->client->ps.stats[STAT_DEAD_YAW] = (int)vectoyaw(dir);
}

/*
==================
player_die
==================
*/
void player_die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker,
                 int damage, int meansOfDeath, int iWeapon, const float *vDir,
                 int hitLoc )
{
	int contents;

	if ( self->client->ps.pm_type >= PM_DEAD )
	{
		return;
	}

	Scr_AddEntity(attacker);
	Scr_Notify(self, scr_const.death, 1);

	self->client->ps.pm_type = self->client->ps.pm_type == PM_NORMAL_LINKED ? PM_DEAD_LINKED : PM_DEAD;
	self->sentient->attacker = attacker;

	contents = SV_PointContents(self->r.currentOrigin, -1, 0x80000000);
	if ( !contents )
	{
		TossClientItems(self);
	}

	self->takedamage = qtrue;
	self->r.contents = CONTENTS_CORPSE;
	self->s.weapon = 0;
	self->r.currentAngles[PITCH] = 0.0f;
	self->r.currentAngles[ROLL] = 0.0f;
	LookAtKiller(self, inflictor, attacker);
	VectorCopy(self->r.currentAngles, self->client->ps.viewangles);
	self->s.loopSound = 0;
	self->r.maxs[2] = 16.0f;
	self->client->respawnTime = level.time + 1700;
	self->handler = ENT_HANDLER_CLIENT_DEAD;
	SV_TrackPlayerDied();
	SV_LinkEntity(self);
}

/*
==================
CheckArmor
==================
*/
static int CheckArmor( gentity_t *ent, int damage, int dflags )
{
	if ( !damage )
	{
		return 0;
	}
	if ( ent->actor )
	{
		return Actor_CheckArmor(ent->actor, damage, dflags);
	}
	return 0;
}

/*
===============
G_GetWeaponHitLocationMultiplier
===============
*/
float G_GetWeaponHitLocationMultiplier( int hitLoc, int weapon )
{
	WeaponDef *weapDef;

	if ( !weapon )
	{
		return g_fHitLocDamageMult[hitLoc];
	}

	weapDef = BG_GetWeaponDef(weapon);

	if ( !weapDef || weapDef->weaponType != WEAPTYPE_BULLET )
	{
		return g_fHitLocDamageMult[hitLoc];
	}

	return weapDef->locationDamageMultipliers[hitLoc];
}

/*
==================
handleDeathInvulnerability
==================
*/
static void handleDeathInvulnerability( gentity_t *targ, int prevHealth, int mod )
{
	gclient_t *client;
	bool bullet;
	bool projectile;
	bool melee;

	client = targ->client;
	if ( prevHealth == client->ps.stats[STAT_MAX_HEALTH] )
	{
		client->invulnerableActivated = false;
	}

	if ( prevHealth == targ->health || targ->health > 0 || prevHealth <= 0 )
	{
		return;
	}

	bullet = (mod == MOD_PISTOL_BULLET || mod == MOD_RIFLE_BULLET || mod == MOD_HEAD_SHOT);
	projectile = (mod == MOD_PROJECTILE || mod == MOD_PROJECTILE_SPLASH);
	melee = player_deathInvulnerableToMelee->current.boolean ? (mod == MOD_MELEE) : false;

	if ( bullet || projectile || melee )
	{
		if ( !client->invulnerableActivated )
		{
			client->invulnerableActivated = true;
			client->invulnerableExpireTime = level.time + player_deathInvulnerableTime->current.integer;
		}
		if ( client->invulnerableActivated && level.time < client->invulnerableExpireTime )
		{
			targ->health = 1;
		}
	}
}

/*
==================
G_DamageNotify
==================
*/
static void G_DamageNotify( scr_string_t notify, gentity_t *targ, gentity_t *attacker, const float *dir, const float *point, int damage, int mod )
{
	Scr_AddString(modNames[mod]);
	if ( point )
	{
		Scr_AddVector(point);
	}
	else
	{
		Scr_AddVector(vec3_origin);
	}
	if ( dir )
	{
		Scr_AddVector(dir);
	}
	else
	{
		Scr_AddVector(vec3_origin);
	}
	Scr_AddEntity(attacker);
	Scr_AddInt(damage);
	Scr_Notify(targ, notify, 5);
}

/*
============
G_Damage
============
*/
void G_Damage( gentity_t *targ, gentity_t *inflictor, gentity_t *attacker, const float *dir, const float *point, int damage, int dflags, int mod, int hitLoc )
{
	gclient_t *client;
	int take = 0;
	int asave;
	int knockback;
	int weapon;
	vec3_t localdir;
	fn_die die;
	fn_pain pain;
	float knockbackMod;
	int prevHealth;

	if ( !targ->takedamage )
	{
		return;
	}

	if ( targ->scr_vehicle && G_IsVehicleImmune(targ, mod, dflags) )
	{
		return;
	}

	client = targ->client;
	if ( client && G_IsPlayerDrivingVehicle(targ) )
	{
		return;
	}

	if ( !inflictor )
	{
		inflictor = &g_entities[ENTITYNUM_WORLD];
	}
	if ( !attacker )
	{
		attacker = &g_entities[ENTITYNUM_WORLD];
	}

	VectorClear(localdir);

	if ( inflictor )
	{
		weapon = inflictor->s.weapon;
	}
	else if ( attacker )
	{
		weapon = attacker->s.weapon;
	}
	else
	{
		weapon = 0;
	}

	if ( targ->actor )
	{
		damage = (int)(G_GetWeaponHitLocationMultiplier(hitLoc, weapon) * (float)damage);
		if ( damage <= 0 )
		{
			return;
		}
	}

	if ( client && (client->noclip || client->ufo) )
	{
		return;
	}

	if ( !dir )
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	else
	{
		Vec3NormalizeTo(dir, localdir);
	}

	knockbackMod = 0.05f;
	if ( client )
	{
		if ( client->ps.pm_flags & PMF_PRONE )
		{
			knockbackMod = 0.01f;
		}
		else if ( client->ps.pm_flags & PMF_DUCKED )
		{
			knockbackMod = 0.025f;
		}
	}

	knockback = (int)(knockbackMod * (float)damage);
	if ( knockback > 60 )
	{
		knockback = 60;
	}

	if ( targ->flags & FL_NO_KNOCKBACK )
	{
		knockback = 0;
	}

	if ( !(dflags & DAMAGE_NO_KNOCKBACK) && knockback && client && !(client->ps.eFlags & (EF_TURRET_PRONE | EF_TURRET_DUCK)) )
	{
		vec3_t kvel;

		VectorScale(localdir, (float)knockback * g_knockback->current.decimal * 0.004f, kvel);
		VectorAdd(client->ps.velocity, kvel, client->ps.velocity);

		if ( targ == attacker && (mod == MOD_PROJECTILE || mod == MOD_PROJECTILE_SPLASH || mod == MOD_GRENADE || mod == MOD_GRENADE_SPLASH) )
		{
			targ->client->ps.velocity[2] *= 0.25;
		}

		if ( !targ->client->ps.pm_time )
		{
			int t = knockback * 2;
			if ( t < 50 )
			{
				t = 50;
			}
			else if ( t > 200 )
			{
				t = 200;
			}
			targ->client->ps.pm_time = t;
			targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		}
	}

	if ( targ->flags & FL_GODMODE )
	{
		return;
	}

	if ( damage < 1 )
	{
		damage = 1;
	}

	asave = CheckArmor(targ, damage, dflags);
	take = damage - asave;

	if ( g_debugDamage->current.boolean )
	{
		Com_Printf("client:%i health:%i damage:%i armor:%i\n", targ->s.number, targ->health, take, asave);
	}

	if ( asave )
	{
		G_DamageNotify(scr_const.damage_armor, targ, attacker, dir, point, asave, mod);
	}

	if ( client )
	{
		client->damage_blood += take;
		if ( dir )
		{
			VectorCopy(localdir, client->damage_from);
			client->damage_fromWorld = qfalse;
		}
		else
		{
			VectorCopy(targ->r.currentOrigin, client->damage_from);
			client->damage_fromWorld = qtrue;
		}
	}

	if ( !take )
	{
		return;
	}

	if ( (targ->flags & FL_DEMI_GODMODE) && targ->health - take <= 0 )
	{
		take = targ->health - 1;
	}

	prevHealth = targ->health;
	targ->health -= take;

	if ( client && client->invulnerableEnabled )
	{
		handleDeathInvulnerability(targ, prevHealth, mod);
	}

	G_DamageNotify(scr_const.damage, targ, attacker, dir, point, take, mod);

	if ( targ->health <= 0 )
	{
		if ( client )
		{
			targ->flags |= FL_NO_KNOCKBACK;
		}

		if ( targ->health < -999 )
		{
			targ->health = -999;
		}

		if ( !client )
		{
			Scr_AddString(modNames[mod]);
			Scr_AddEntity(attacker);
			Scr_Notify(targ, scr_const.death, 2);

			if ( attacker->client && targ->sentient )
			{
				if ( targ->sentient->eTeam == TEAM_AXIS )
				{
					SV_AddToPlayerScore(1);
				}
				else
				{
					SV_AddToPlayerScore(-1);
				}
			}
		}

		if ( targ->sentient )
		{
			targ->sentient->attacker = attacker;
		}

		die = entityHandlers[targ->handler].die;
		if ( die )
		{
			die(targ, inflictor, attacker, take, mod, inflictor->s.weapon, localdir, hitLoc);
		}

		if ( !targ->r.inuse )
		{
			return;
		}
	}
	else
	{
		pain = entityHandlers[targ->handler].pain;
		if ( pain )
		{
			pain(targ, attacker, take, point, mod, localdir, hitLoc);
		}
	}

	if ( targ->client )
	{
		if ( targ->health < 0 )
		{
			targ->health = 0;
		}
		targ->client->ps.stats[STAT_HEALTH] = targ->health;
	}
}

/*
==================
G_CanRadiusDamage
==================
*/
qboolean G_CanRadiusDamage( gentity_t *targ, const float *centerPos, float radius )
{
	return G_CanRadiusDamageFromPos(targ, targ->r.currentOrigin, centerPos, radius, qtrue);
}

/*
==================
G_CanRadiusDamageFromPos
==================
*/
qboolean G_CanRadiusDamageFromPos( gentity_t *targ, const float *targetPos, const float *centerPos, float radius, unsigned char useEyeOffset )
{
	float halfWidth;
	float halfHeight;
	vec3_t dest[5];
	vec3_t forward;
	vec3_t right;
	vec3_t eyePos;
	vec3_t entOrigin;
	int i;

	halfWidth = 15.0f;

	if ( !(targ->r.contents & CONTENTS_RADIUS_DAMAGE_EXEMPT) )
	{
		if ( Vec3DistanceSq(targetPos, centerPos) >= radius * radius )
		{
			return qfalse;
		}
	}

	VectorCopy(targ->r.currentOrigin, entOrigin);

	if ( targ->sentient )
	{
		if ( targ->client )
		{
			halfWidth = 8.0f;
		}

		forward[0] = centerPos[0] - targetPos[0];
		forward[1] = centerPos[1] - targetPos[1];
		forward[2] = 0.0f;
		Vec3Normalize(forward);

		right[0] = -forward[1];
		right[1] = forward[0];
		right[2] = forward[2];

		Sentient_GetEyePosition(targ->sentient, eyePos);
		halfHeight = (eyePos[2] - entOrigin[2]) * 0.5f;

		if ( useEyeOffset )
		{
			VectorAdd(eyePos, targetPos, dest[0]);
			VectorScale(dest[0], 0.5f, dest[0]);
		}
		else
		{
			dest[0][0] = targetPos[0];
			dest[0][1] = targetPos[1];
			dest[0][2] = targetPos[2] + halfHeight;
		}

		VectorMA(dest[0], halfWidth, right, dest[1]);
		dest[1][2] += halfHeight;
		VectorMA(dest[0], halfWidth, right, dest[2]);
		dest[2][2] -= halfHeight;
		VectorMA(dest[0], -halfWidth, right, dest[3]);
		dest[3][2] += halfHeight;
		VectorMA(dest[0], -halfWidth, right, dest[4]);
		dest[4][2] -= halfHeight;
	}
	else
	{
		VectorAdd(targ->r.absmin, targ->r.absmax, dest[0]);
		VectorScale(dest[0], 0.5f, dest[0]);

		VectorCopy(dest[0], dest[1]);
		dest[1][0] += 15.0f;
		dest[1][1] += 15.0f;

		VectorCopy(dest[0], dest[2]);
		dest[2][0] += 15.0f;
		dest[2][1] -= 15.0f;

		VectorCopy(dest[0], dest[3]);
		dest[3][0] -= 15.0f;
		dest[3][1] += 15.0f;

		VectorCopy(dest[0], dest[4]);
		dest[4][0] -= 15.0f;
		dest[4][1] -= 15.0f;
	}

	if ( targ->sentient )
	{
		for ( i = 0; i < 5; i++ )
		{
			if ( G_LocationalTracePassed(centerPos, dest[i], targ->s.number, MASK_CAN_RADIUS_DAMAGE) )
			{
				return qtrue;
			}
		}
	}
	else
	{
		for ( i = 0; i < 5; i++ )
		{
			if ( G_LocationalTracePassed(dest[i], centerPos, targ->s.number, MASK_CAN_RADIUS_DAMAGE) )
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

/*
============
G_RadiusDamage
============
*/
qboolean G_RadiusDamage( const float *origin, gentity_t *attacker, float fInnerDamage, float fOuterDamage, float radius, gentity_t *ignore, int mod )
{
	float points;
	float dist;
	gentity_t *ent;
	int entityList[MAX_GENTITIES];
	int numListedEntities;
	vec3_t mins;
	vec3_t maxs;
	vec3_t v;
	vec3_t dir;
	int i;
	int e;
	qboolean hitClient = qfalse;
	float boxradius;

	if ( !attacker )
	{
		return qfalse;
	}

	if ( radius < 1.0f )
	{
		radius = 1.0f;
	}

	boxradius = radius * 1.4142135f;

	for ( i = 0; i < 3; i++ )
	{
		mins[i] = origin[i] - boxradius;
		maxs[i] = origin[i] + boxradius;
	}

	numListedEntities = CM_AreaEntities(mins, maxs, entityList, MAX_GENTITIES, -1);

	for ( e = 0; e < numListedEntities; e++ )
	{
		ent = &g_entities[entityList[e]];

		if ( ent == ignore )
		{
			continue;
		}

		if ( !ent->takedamage )
		{
			continue;
		}

		if ( !ent->r.bmodel )
		{
			VectorSubtract(ent->r.currentOrigin, origin, v);
		}
		else
		{
			for ( i = 0; i < 3; i++ )
			{
				if ( origin[i] < ent->r.absmin[i] )
				{
					v[i] = ent->r.absmin[i] - origin[i];
				}
				else if ( origin[i] > ent->r.absmax[i] )
				{
					v[i] = origin[i] - ent->r.absmax[i];
				}
				else
				{
					v[i] = 0.0f;
				}
			}
		}

		dist = Vec3Length(v);

		if ( dist >= radius )
		{
			continue;
		}

		if ( ent->client && level.bPlayerIgnoreRadiusDamage )
		{
			continue;
		}

		points = fOuterDamage + (fInnerDamage - fOuterDamage) * (1.0f - dist / radius);

		if ( G_CanRadiusDamageFromPos(ent, ent->r.currentOrigin, origin, radius, qtrue) )
		{
			if ( LogAccuracyHit(ent, attacker) )
			{
				hitClient = qtrue;
			}

			VectorSubtract(ent->r.currentOrigin, origin, dir);
			dir[2] += 24.0f;

			G_Damage(ent, NULL, attacker, dir, origin, (int)points, DAMAGE_RADIUS | DAMAGE_NO_KNOCKBACK, mod, HITLOC_NONE);
		}
	}

	return hitClient;
}

/*
===============
G_GetHitLocationString
===============
*/
scr_string_t G_GetHitLocationString( int hitLoc )
{
	return g_HitLocConstNames[hitLoc];
}
