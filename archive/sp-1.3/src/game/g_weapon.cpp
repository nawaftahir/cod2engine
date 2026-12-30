#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"

#define MAX_BULLET_RECURSIONS 12

const float WEAPON_MAX_RANGE = 8192.0f;

// Original name unknown.
static void RightFromForward( const vec3_t forward, vec3_t right )
{
	float x = forward[0];

	right[0] = forward[1];
	right[1] = -x;
	right[2] = 0;
}

bool Melee_Trace( gentity_t *ent, weaponParms *wp, int damage, float range, float width, float height, trace_t *trace, vec3_t hitOrigin )
{
	static const vec2_t traceOffsets[] =
	{
		{ 0.0f, 0.0f},
		{ 1.0f, 1.0f},
		{ 1.0f, -1.0f},
		{ -1.0f, 1.0f},
		{ -1.0f, -1.0f},
	};
	vec3_t endPos;
	int traceIndex;
	int numTraces;

	numTraces = width <= 0 && height <= 0 ? 1 : ARRAY_COUNT(traceOffsets);

	for ( traceIndex = 0; traceIndex < numTraces; traceIndex++ )
	{
		VectorMA(wp->muzzleTrace, range, wp->forward, endPos);

		VectorMA(endPos, width * traceOffsets[traceIndex][0], wp->right, endPos);
		VectorMA(endPos, (height * traceOffsets[traceIndex][1]), wp->up, endPos);

		G_LocationalTrace(trace, wp->muzzleTrace, endPos, ent->s.number, MASK_SHOT, bulletPriorityMap);
		Vec3Lerp(wp->muzzleTrace, endPos, trace->fraction, hitOrigin);

		if ( !traceIndex )
		{
			G_CheckHitTriggerDamage(ent, wp->muzzleTrace, hitOrigin, damage, MOD_MELEE);
		}

		if ( trace->surfaceFlags & SURF_NOIMPACT )
		{
			continue;
		}

		if ( trace->fraction == 1.0f )
		{
			continue;
		}

		return true;
	}

	return false;
}

void Weapon_Melee( gentity_t *ent, weaponParms *wp, float range, float width, float height )
{
	trace_t tr;
	gentity_t *traceEnt;
	gentity_t *tent;
	int damage;
	vec3_t endpos;

	assert(wp);
	assert(wp->weapDef);

	damage = BG_GetWeaponDef(ent->s.weapon)->meleeDamage;

	if ( !Melee_Trace(ent, wp, damage, range, width, height, &tr, endpos) )
	{
		return;
	}

	traceEnt = &g_entities[tr.entityNum];

	if ( traceEnt->client || traceEnt->actor )
		tent = G_TempEntity(endpos, EV_MELEE_HIT);
	else
		tent = G_TempEntity(endpos, EV_MELEE_MISS);

	tent->s.otherEntityNum = tr.entityNum;
	tent->s.eventParm = DirToByte(tr.normal);
	tent->s.weapon = ent->s.weapon;

	if ( tr.entityNum == ENTITYNUM_WORLD )
	{
		return;
	}

	if ( !traceEnt->takedamage )
	{
		return;
	}

	G_Damage( traceEnt, ent, ent, wp->forward, endpos, damage + G_rand() % 5, 0, MOD_MELEE, tr.partGroup );
}

/*
===============
Bullet_GetDamage
===============
*/
int Bullet_GetDamage( const weaponParms *wp, const gentity_t *target, float dist )
{
	int damage;
	int minDamage;
	float range;
	float lerpAmount;

	if ( wp->weapDef->weaponClass == WEAPCLASS_TURRET && target->client )
	{
		damage = wp->weapDef->playerDamage;
		minDamage = wp->weapDef->minPlayerDamage;
	}
	else
	{
		damage = wp->weapDef->damage;
		minDamage = wp->weapDef->minDamage;
	}

	if ( dist < wp->weapDef->maxDamageRange )
	{
		return damage;
	}

	if ( dist < wp->weapDef->minDamageRange )
	{
		range = wp->weapDef->minDamageRange - wp->weapDef->maxDamageRange;

		if ( range == 0 )
		{
			return damage;
		}

		lerpAmount = (dist - wp->weapDef->maxDamageRange) / range;
		return (int)lerp( damage, minDamage, lerpAmount );
	}

	return minDamage;
}

// Empty and unused; original name unknown.
void G_Weapon_Stub(void)
{
}

/*
===============
gunrandom
===============
*/
void gunrandom( float *x, float *y )
{
	float theta, r, sinT, cosT;

	theta = G_random() * 360;
	r = G_random();

	FastSinCos((theta * RADINDEG), &sinT, &cosT);

	*x = r * cosT;
	*y = r * sinT;
}

/*
===============
Bullet_Endpos
===============
*/
void Bullet_Endpos( float spread, vec3_t end, const weaponParms *wp, float maxRange )
{
	float right;
	float up;
	float aimOffset;
	float aimAngle;

	assert(!IS_NAN(spread));
	assert(end);
	assert(wp);

	aimAngle = tan( spread * 0.017453292f );
	aimOffset = aimAngle * maxRange;
	assert(!IS_NAN(aimOffset));

	gunrandom(&right, &up);

	right *= aimOffset;
	up    *= aimOffset;
	assert(!IS_NAN(right));
	assert(!IS_NAN(up));

	assert(!IS_NAN((wp->muzzleTrace)[0]) && !IS_NAN((wp->muzzleTrace)[1]) && !IS_NAN((wp->muzzleTrace)[2]));

	assert(!IS_NAN((wp->forward)[0]) && !IS_NAN((wp->forward)[1]) && !IS_NAN((wp->forward)[2]));
	assert(!IS_NAN((wp->right)[0]) && !IS_NAN((wp->right)[1]) && !IS_NAN((wp->right)[2]));
	assert(!IS_NAN((wp->up)[0]) && !IS_NAN((wp->up)[1]) && !IS_NAN((wp->up)[2]));

	VectorMA(wp->muzzleTrace, maxRange, wp->forward, end);
	assert(!IS_NAN((end)[0]) && !IS_NAN((end)[1]) && !IS_NAN((end)[2]));

	VectorMA(end, right, wp->right, end);
	VectorMA(end, up, wp->up, end);
	assert(!IS_NAN((end)[0]) && !IS_NAN((end)[1]) && !IS_NAN((end)[2]));
}

/*
===============
Bullet_Fire
===============
*/
void Bullet_Fire( gentity_t *attacker, float spread, weaponParms *wp, const gentity_t *weaponEnt )
{
	vec3_t end;

	assert(attacker);
	assert(wp);
	assert(wp->weapDef);
	assert(wp->weapDef->weaponType == WEAPTYPE_BULLET);

	Bullet_Endpos(spread, end, wp, 8192);
	Bullet_Fire_Extended(!weaponEnt ? ENTITYNUM_WORLD : weaponEnt->s.number, attacker, wp->muzzleTrace, end, 1.0f, 0, wp, !weaponEnt ? ENTITYNUM_WORLD : weaponEnt->s.number);
}

// Original name unknown.
static int Bullet_ImpactEvent( const WeaponDef *weapDef )
{
	if ( weapDef->armorPiercing )
	{
		return EV_BULLET_HIT_AP;
	}

	return weapDef->rifleBullet ? EV_SHOTGUN_HIT : EV_BULLET_HIT_LARGE;
}

void Bullet_Fire_Extended( int sourceEntityNum, gentity_t *attacker, float *start, const float *end, float damageMultiplier, int recursion, const weaponParms *wp, int weaponEntityNum )
{
	trace_t tr;
	gentity_t *tent;
	gentity_t *traceEnt;
	int dflags;
	int iMOD;
	int damage;
	int iTeamFlags;
	vec3_t dist;
	vec3_t endpos;
	vec3_t reflect;
	vec3_t right;
	vec3_t dir;
	float dot;
	byte *priorityMap;

	dflags = 0;

	if ( recursion > MAX_BULLET_RECURSIONS )
	{
		Com_Printf("Bullet_Fire_Extended: Too many recursions, bullet aborted\n");
		return;
	}

	if ( wp->weapDef->rifleBullet )
	{
		iMOD = MOD_RIFLE_BULLET;
		dflags = DAMAGE_PASSTHRU;
	}
	else
	{
		iMOD = MOD_PISTOL_BULLET;
	}

	if ( wp->weapDef->armorPiercing )
	{
		dflags |= DAMAGE_NO_ARMOR;
	}

	if ( wp->weapDef->rifleBullet )
		priorityMap = riflePriorityMap;
	else
		priorityMap = bulletPriorityMap;

	G_LocationalTrace(&tr, start, end, sourceEntityNum, MASK_SHOT, priorityMap);
	Vec3Lerp(start, end, tr.fraction, endpos);

	if ( attacker && attacker->sentient )
	{
		iTeamFlags = 1 << Sentient_EnemyTeam(attacker->sentient->eTeam);
		Actor_BroadcastPointEvent(attacker, AI_EV_GUNSHOT, iTeamFlags, start, 0);

		if ( attacker->client )
			Actor_BroadcastLineEvent(attacker, AI_EV_BULLET, iTeamFlags | (1 << attacker->sentient->eTeam), start, endpos, 0);
		else
			Actor_BroadcastLineEvent(attacker, AI_EV_BULLET, iTeamFlags, start, endpos, 0);
	}

	G_CheckHitTriggerDamage(attacker, start, endpos, wp->weapDef->damage, iMOD);
	traceEnt = &g_entities[tr.entityNum];

	VectorSubtract(end, start, reflect);
	Vec3Normalize(reflect);
	dot = DotProduct(reflect, tr.normal) * -2.0f;
	VectorMA(reflect, dot, tr.normal, reflect);

	// no impact effect when an AI hits its own team
	if ( !( tr.surfaceFlags & SURF_SKY ) && tr.fraction < 1.0f
		&& !( traceEnt->sentient && attacker->actor && traceEnt->sentient->eTeam == attacker->sentient->eTeam ) )
	{
		if ( traceEnt->sentient && !tr.surfaceFlags )
		{
			tr.surfaceFlags = SURF_TYPE_FLESH << 20;
		}

		if ( traceEnt->client )
		{
			tent = G_TempEntity(endpos, wp->weapDef->rifleBullet ? EV_BULLET_HIT_CLIENT_LARGE : EV_BULLET_HIT_CLIENT_SMALL);
			tent->s.surfType = (tr.surfaceFlags & 0x1F00000) >> 20;
			tent->s.otherEntityNum = weaponEntityNum;
		}
		else
		{
			tent = G_TempEntity(endpos, Bullet_ImpactEvent(wp->weapDef));
			tent->s.eventParm = DirToByte(tr.normal);
			tent->s.scale = DirToByte(reflect);
			tent->s.surfType = (tr.surfaceFlags & 0x1F00000) >> 20;
			tent->s.otherEntityNum = weaponEntityNum;

			if ( tr.entityNum != ENTITYNUM_NONE )
			{
				Scr_AddEntity(attacker);
				Scr_Notify(traceEnt, scr_const.bullethit, 1);
			}
		}
	}

	if ( tr.contents & SURF_NOIMPACT )
	{
		VectorSubtract(end, start, dir);
		Vec3Normalize(dir);
		dot = -DotProduct(tr.normal, dir);
		dot = ( dot >= 0.125f ) ? 0.25f / dot : 0.0f;
		VectorMA(endpos, dot, dir, start);
		Bullet_Fire_Extended(sourceEntityNum, attacker, start, end, damageMultiplier, recursion + 1, wp, weaponEntityNum);
		return;
	}

	if ( !traceEnt->takedamage )
	{
		return;
	}

	if ( traceEnt == attacker )
	{
		return;
	}

	VectorSubtract(start, endpos, dist);
	damage = Bullet_GetDamage(wp, traceEnt, Vec3Length(dist)) * damageMultiplier;

	if ( attacker->actor && attacker->tagInfo && attacker->tagInfo->parent == traceEnt )
	{
		Com_DPrintf("^3AI Shooting through vehicle\n");
		Bullet_Fire_Extended(traceEnt->s.number, attacker, endpos, end, damageMultiplier, recursion + 1, wp, weaponEntityNum);
		return;
	}

	if ( traceEnt->sentient && attacker->actor && traceEnt->sentient->eTeam == attacker->sentient->eTeam )
	{
		Com_DPrintf("^3Ignoring AI shooting teammate\n");
		Bullet_Fire_Extended(traceEnt->s.number, attacker, endpos, end, damageMultiplier, recursion + 1, wp, weaponEntityNum);
		return;
	}

	// bullets that pass the player by more than 8 units go on
	if ( traceEnt->client )
	{
		vec3_t delta;
		VectorSubtract(endpos, traceEnt->client->ps.origin, delta);
		RightFromForward(wp->forward, right);
		Vec3Normalize(right);

		if ( I_fabs(DotProduct(delta, right)) > 8.0f )
		{
			Bullet_Fire_Extended(traceEnt->s.number, attacker, endpos, end, damageMultiplier, recursion + 1, wp, weaponEntityNum);
			return;
		}
	}

	G_Damage(traceEnt, attacker, attacker, wp->forward, endpos, damage, dflags, iMOD, tr.partGroup);

	if ( traceEnt->sentient && ( dflags & DAMAGE_PASSTHRU ) )
	{
		Bullet_Fire_Extended(traceEnt->s.number, attacker, endpos, end, damageMultiplier * 0.5f, recursion + 1, wp, weaponEntityNum);
	}
}

/*
===============
weapon_grenadelauncher_fire
===============
*/
gentity_t *weapon_grenadelauncher_fire( gentity_t *ent, int grenType, weaponParms *wp )
{
	gentity_t *m;
	vec3_t vTossVel;
	float dot;

	assert(ent);
	assert(wp);

	VectorScale(wp->forward, wp->weapDef->projectileSpeed, vTossVel);
	vTossVel[2] += wp->weapDef->projectileSpeedUp;

	m = fire_grenade(ent, wp->muzzleTrace, vTossVel, grenType, wp->weapDef->fuseTime);

	Vec3Normalize(vTossVel);
	dot = DotProduct(ent->client->ps.velocity, vTossVel);
	VectorMA(m->s.pos.trDelta, dot, vTossVel, m->s.pos.trDelta);

	return m;
}

/*
===============
Weapon_RocketLauncher_Fire
===============
*/
void Weapon_RocketLauncher_Fire( gentity_t *ent, float spread, weaponParms *wp )
{
	float fKickDist;
	float fRandomRight;
	float fRandomUp;
	float fAimOffset;
	vec3_t dir;
	vec3_t launchpos;
	gentity_t *m;

	assert(ent);
	assert(wp);

	fKickDist = 16;
	fAimOffset = (float)tan(spread * RADINDEG) * 16.0f;

	gunrandom(&fRandomRight, &fRandomUp);

	fRandomRight *= fAimOffset;
	fRandomUp *= fAimOffset;

	VectorScale(wp->forward, 16.0f, dir);

	VectorMA(dir, fRandomRight, wp->right, dir);
	VectorMA(dir, fRandomUp, wp->up, dir);

	Vec3Normalize(dir);
	VectorCopy(wp->muzzleTrace, launchpos);

	m = fire_rocket(ent, launchpos, dir);

	if ( ent->client )
	{
		VectorMA(ent->client->ps.velocity, -64, wp->forward, ent->client->ps.velocity);
	}
}

/*
===============
LogAccuracyHit
===============
*/
qboolean LogAccuracyHit( gentity_t *target, gentity_t *attacker )
{
	assert(target);
	assert(attacker);

	if ( !target->takedamage )
	{
		return qfalse;
	}

	if ( target == attacker )
	{
		return qfalse;
	}

	if ( !target->client )
	{
		return qfalse;
	}

	if ( !attacker->client )
	{
		return qfalse;
	}

	if ( target->client->ps.stats[STAT_HEALTH] <= 0 )
	{
		return qfalse;
	}

	return qtrue;
}

void CalcMuzzlePoints( gentity_t *ent, weaponParms *wp )
{
	vec3_t viewang;

	VectorCopy(ent->client->ps.viewangles, viewang);

	if ( !(ent->client->ps.eFlags & 0x20000) )
	{
		viewang[0] = ent->client->fGunPitch;
		viewang[1] = ent->client->fGunYaw;
	}

	AngleVectors(viewang, wp->forward, wp->right, wp->up);
	G_GetPlayerViewOrigin(ent, wp->muzzleTrace);

	wp->muzzleTrace[0] += ent->client->fGunXOfs;
	wp->muzzleTrace[1] += ent->client->fGunYOfs;
	wp->muzzleTrace[2] += ent->client->fGunZOfs;
}

/*
===============
FireWeapon
===============
*/
void FireWeapon( gentity_t *ent )
{
	weaponParms wp;
	float aimSpreadScale, fAimSpreadAmount, minSpread, maxSpread;

	if ( ent->client->ps.eFlags & (0x20000 | EF_TURRET_ACTIVE) && ent->active )
	{
		return;
	}

	wp.weapDef = BG_GetWeaponDef(ent->s.weapon);
	CalcMuzzlePoints(ent, &wp);

	aimSpreadScale = ent->client->currentAimSpreadScale;
	BG_GetSpreadForWeapon(&ent->client->ps, ent->s.weapon, &minSpread, &maxSpread);

	if ( ent->client->ps.fWeaponPosFrac == 1.0f )
		fAimSpreadAmount = wp.weapDef->adsSpread + (maxSpread - wp.weapDef->adsSpread) * aimSpreadScale;
	else
		fAimSpreadAmount = minSpread + (maxSpread - minSpread) * aimSpreadScale;

	if ( wp.weapDef->weaponType == WEAPTYPE_BULLET )
	{
		Bullet_Fire(ent, fAimSpreadAmount, &wp, ent);
		return;
	}

	if ( wp.weapDef->weaponType == WEAPTYPE_GRENADE )
	{
		weapon_grenadelauncher_fire(ent, ent->s.weapon, &wp);
		return;
	}

	if ( wp.weapDef->weaponType == WEAPTYPE_PROJECTILE )
	{
		Weapon_RocketLauncher_Fire(ent, fAimSpreadAmount, &wp);
		return;
	}

	Com_Error(ERR_DROP, "\x15" "Unknown weapon type %i for %s\n", wp.weapDef->weaponType, wp.weapDef->szInternalName);
}

/*
===============
G_UseOffHand
===============
*/
void G_UseOffHand( gentity_t *ent )
{
	weaponParms wp;

	assert(ent->client);
	assert(ent->client->ps.offHandIndex != WP_NONE);

	wp.weapDef = BG_GetWeaponDef(ent->client->ps.offHandIndex);
	assert(wp.weapDef->weaponType == WEAPTYPE_GRENADE);

	CalcMuzzlePoints(ent, &wp);
	weapon_grenadelauncher_fire(ent, ent->client->ps.offHandIndex, &wp);
}

/*
===============
FireWeaponMelee
===============
*/
void FireWeaponMelee( gentity_t *ent )
{
	weaponParms wp;

	assert(ent);
	assert(ent->client);

	if ( ent->client->ps.eFlags & (0x20000 | EF_TURRET_ACTIVE) && ent->active )
	{
		return;
	}

	wp.weapDef = BG_GetWeaponDef(ent->s.weapon);

	G_GetPlayerViewOrigin(ent, wp.muzzleTrace);
	G_GetPlayerViewDirection(ent, wp.forward, wp.right, wp.up);

	assert(player_meleeRange);
	assert(player_meleeWidth);
	assert(player_meleeHeight);

	Weapon_Melee( ent, &wp, player_meleeRange->current.decimal, player_meleeWidth->current.decimal, player_meleeHeight->current.decimal );
}

qboolean G_GivePlayerWeapon( playerState_t *pPS, int iWeaponIndex )
{
	WeaponDef *weapDef;
	WeaponDef *oldWeapDef;
	int iCurrIndex;
	int newOffHandIndex;
	int weaponSlot;

	if ( Com_BitCheck(pPS->weapons, iWeaponIndex) )
	{
		return qfalse;
	}

	weapDef = BG_GetWeaponDef(iWeaponIndex);

	if ( weapDef->weaponClass == WEAPCLASS_TURRET )
	{
		return qfalse;
	}

	if ( weapDef->weaponClass == WEAPCLASS_NON_PLAYER )
	{
		return qfalse;
	}

	Com_BitSet(pPS->weapons, iWeaponIndex);
	Com_BitClear(pPS->weaponrechamber, iWeaponIndex);

	if ( weapDef->weaponClass == WEAPCLASS_ITEM )
	{
		return qtrue;
	}

	if ( weapDef->offhandClass != OFFHAND_CLASS_NONE )
	{
		if ( !pPS->offHandIndex )
		{
			pPS->offHandIndex = iWeaponIndex;
			G_SetEquippedOffHand(pPS->clientNum, pPS->offHandIndex);
		}
		else
		{
			if ( BG_WeaponAmmo(pPS, pPS->offHandIndex) <= 0 )
			{
				oldWeapDef = BG_GetWeaponDef(pPS->offHandIndex);
				newOffHandIndex = BG_GetFirstAvailableOffhand(pPS, oldWeapDef->offhandClass);

				if ( newOffHandIndex )
					pPS->offHandIndex = newOffHandIndex;
				else
					pPS->offHandIndex = iWeaponIndex;

				G_SetEquippedOffHand(pPS->clientNum, pPS->offHandIndex);
			}
		}

		return qtrue;
	}

	weaponSlot = weapDef->weaponSlot;

	if ( weaponSlot > 0 && weaponSlot <= 2 )
	{
		if ( !pPS->weaponslots[SLOT_PRIMARY] )
		{
			pPS->weaponslots[SLOT_PRIMARY] = iWeaponIndex;
		}
		else if ( !pPS->weaponslots[SLOT_PRIMARYB] )
		{
			pPS->weaponslots[SLOT_PRIMARYB] = iWeaponIndex;
		}
	}

	for ( iCurrIndex = weapDef->altWeaponIndex; iCurrIndex && !Com_BitCheck(pPS->weapons, iCurrIndex); iCurrIndex = BG_GetWeaponDef(iCurrIndex)->altWeaponIndex )
	{
		Com_BitSet(pPS->weapons, iCurrIndex);
		Com_BitClear(pPS->weaponrechamber, iWeaponIndex);
	}

	return qtrue;
}

/*
===============
G_SetupWeaponDef
===============
*/
void G_SetupWeaponDef()
{
	Com_DPrintf("----------------------\n");
	Com_DPrintf("Game: G_SetupWeaponDef\n");

	if ( !bg_iNumWeapons )
	{
		SV_SetWeaponInfoMemory();
		ClearRegisteredItems();

		BG_ClearWeaponDef();
		BG_FillInAmmoItems(G_RegisterWeapon);

		G_GetWeaponIndexForName("defaultweapon");
	}

	Com_DPrintf("----------------------\n");
}

/*
===============
G_GetWeaponIndexForName
===============
*/
int G_GetWeaponIndexForName( const char *name )
{
	return level.initializing ? BG_GetWeaponIndexForName(name, G_RegisterWeapon) : BG_FindWeaponIndexForName(name);
}

/*
===============
G_SelectWeaponIndex
===============
*/
void G_SelectWeaponIndex( int clientNum, int iWeaponIndex )
{
	SV_GameSendServerCommand(clientNum, va("sw %i", iWeaponIndex));
}

/*
===============
G_SetEquippedOffHand
===============
*/
void G_SetEquippedOffHand( int clientNum, int offHandIndex )
{
	SV_GameSendServerCommand(clientNum, va("offhand %i", offHandIndex));
}

