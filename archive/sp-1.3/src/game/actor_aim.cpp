#include "../qcommon/qcommon.h"
#include "g_local.h"

static const float ACTOR_MAX_ACCURAY_DISTANCE = 4000.0f;
static const float MELEE_RANGE = 64.0f;
static const float CROUCH_ACCURACY = 0.8f;
static const float PRONE_ACCURACY = 0.5f;
static const float MISS_HEIGHT = -44.0f;

static float Actor_GetWeaponAccuracy( int accuracyType, const WeaponDef *weapDef, float dist )
{
	float frac;

	frac = dist / ACTOR_MAX_ACCURAY_DISTANCE;
	if ( frac > 1.0f )
	{
		frac = 1.0f;
	}

	if ( !weapDef->accuracyGraphKnots[accuracyType] || !weapDef->accuracyGraphKnotCount[accuracyType] )
	{
		switch ( accuracyType )
		{
		case 0:
			Com_Error(ERR_DROP, "\x15" "No 'AI vs AI' accuracy graph for weapon '%s'", weapDef->szInternalName);
			break;
		case 1:
			Com_Error(ERR_DROP, "\x15" "No 'AI vs Player' accuracy graph for weapon '%s'", weapDef->szInternalName);
			break;
		}
	}

	return GraphGetValueFromFraction(weapDef->accuracyGraphKnotCount[accuracyType], weapDef->accuracyGraphKnots[accuracyType], frac);
}

static float LateralMovementFactor( actor_t *self, sentient_t *enemy )
{
	vec3_t delta;
	vec3_t oldPos;
	vec3_t pos;
	vec3_t myPos;
	vec3_t dir;
	float dist;
	int time;

	Sentient_GetTrailPos(enemy, oldPos, &time);
	time = level.time - time;
	Sentient_GetEyePosition(enemy, pos);
	VectorSubtract(oldPos, pos, delta);
	dist = Vec3Normalize(delta);
	if ( dist < 0.01 )
	{
		return 0.0f;
	}

	Sentient_GetOrigin(self->sentient, myPos);
	VectorSubtract(pos, myPos, dir);
	Vec3Normalize(dir);

	dist /= (float)(enemy->ent->client->ps.speed * time) / 1000.0f;
	return (1.0f - I_fabs(DotProduct(dir, delta))) * dist;
}

static float Actor_GetAdjustedAccuracy( actor_t *self, sentient_t *enemy, float dist, WeaponDef *weapDef )
{
	float stanceMod;
	float stationary;
	float stationaryAccuracy;
	float rawWeaponAccuracy;
	float finalAccuracy;
	int accuracyType;
	int hitLocations;
	vec3_t origin;
	vec3_t eye;
	vec3_t mid;

	stanceMod = 1.0f;
	accuracyType = enemy->ent->client ? 1 : 0;
	rawWeaponAccuracy = Actor_GetWeaponAccuracy(accuracyType, weapDef, dist);

	if ( accuracyType && ( !ai_vsPlayerUseAccuGraphOnly->current.boolean || accuracyType != 1 ) )
	{
		stationaryAccuracy = rawWeaponAccuracy * self->accuracyStationaryMod;
		if ( enemy->ent->client )
		{
			stationary = 1.0f - LateralMovementFactor(self, enemy);
		}
		else
		{
			stationary = 0.0f;
		}

		finalAccuracy = rawWeaponAccuracy * self->accuracy;
		if ( finalAccuracy < 0.0f )
		{
			finalAccuracy = 0.0f;
		}

		finalAccuracy = (1.0f - stationary) * finalAccuracy + stationary * stationaryAccuracy;

		if ( enemy->ent->client )
		{
			if ( enemy->ent->client->ps.pm_flags & PMF_PRONE )
			{
				stanceMod = g_accuracyStanceProneMod->current.decimal;
			}
			else if ( enemy->ent->client->ps.pm_flags & PMF_DUCKED )
			{
				stanceMod = g_accuracyStanceCrouchMod->current.decimal;
			}

			hitLocations = 0;
			VectorCopy(enemy->ent->client->ps.origin, origin);
			Sentient_GetEyePosition(enemy, eye);
			VectorSubtract(origin, eye, mid);
			VectorMA(eye, 0.5f, mid, mid);

			if ( Actor_CanSeeEntityPoint(self, origin, enemy->ent) )
			{
				hitLocations++;
			}
			if ( Actor_CanSeeEntityPoint(self, mid, enemy->ent) )
			{
				hitLocations++;
			}
			if ( Actor_CanSeeEntityPoint(self, eye, enemy->ent) )
			{
				hitLocations++;
			}

			if ( hitLocations == 2 )
			{
				stanceMod *= CROUCH_ACCURACY;
			}
			else if ( hitLocations == 1 )
			{
				stanceMod *= PRONE_ACCURACY;
			}
			else if ( hitLocations == 0 )
			{
				stanceMod = 0.1f;
			}
		}

		finalAccuracy *= stanceMod;
		if ( enemy->ent->client && ( g_gameskill->current.integer == 0 || g_gameskill->current.integer == 1 ) )
		{
			finalAccuracy *= 0.5f;
		}
		return finalAccuracy;
	}

	return rawWeaponAccuracy * self->accuracy;
}

static float Actor_GetFinalAccuracy( actor_t *self, weaponParms *wp, float accuracyMod )
{
	vec3_t eyePos;
	vec3_t myPos;
	vec3_t enemyPos;
	vec3_t vDelta;
	float accuracy;

	Sentient_GetEyePosition(self->sentient->enemy, eyePos);
	Sentient_GetOrigin(self->sentient, myPos);
	Sentient_GetOrigin(self->sentient->enemy, enemyPos);
	VectorSubtract(myPos, enemyPos, vDelta);
	accuracy = Actor_GetAdjustedAccuracy(self, self->sentient->enemy, Vec3Length(vDelta), wp->weapDef) * accuracyMod;
	accuracy = I_fclamp(accuracy, 0.0f, 1.0f);
	self->debugLastAccuracy = accuracy;
	return accuracy;
}

void Actor_FillWeaponParms( actor_t *self, weaponParms *wp )
{
	VectorCopy(self->vLookForward, wp->forward);
	VectorCopy(self->vLookRight, wp->right);
	VectorCopy(self->vLookUp, wp->up);
	if ( !Actor_GetMuzzleInfo(self, wp->muzzleTrace, wp->gunForward) )
	{
		Actor_GetEyePosition(self, wp->muzzleTrace);
		VectorCopy(wp->forward, wp->gunForward);
	}
}

void Actor_HitSentient( weaponParms *wp, sentient_t *enemy, float accuracy )
{
	vec3_t target;
	float width;
	float height;
	vec3_t dirForward;
	vec3_t dirRight;
	float headHeight;

	Sentient_GetEyePosition(enemy, target);
	headHeight = Sentient_GetHeadHeight(enemy);
	VectorSubtract(target, wp->muzzleTrace, dirForward);
	Vec3Normalize(dirForward);
	Vec3Cross(dirForward, wp->up, dirRight);
	Vec3Normalize(dirRight);

	if ( enemy->ent->client )
	{
		width = 8.0f;
		height = MISS_HEIGHT;
	}
	else
	{
		float fInaccuracy = 1.0f - accuracy;
		width = fInaccuracy * 0.9f + 0.1f;
		width *= actorMaxs[1];
		height = (fInaccuracy + 1.0f) * 0.5f;
		height *= MISS_HEIGHT;
	}

	width *= G_crandom();
	height *= G_random();
	height += headHeight;
	VectorMA(target, width, dirRight, target);
	VectorMA(target, height, wp->up, target);
	VectorSubtract(target, wp->muzzleTrace, wp->forward);
	Vec3Normalize(wp->forward);
}

void Actor_HitTarget( const weaponParms *wp, const float *target, float *forward )
{
	vec3_t dirForward;
	vec3_t dirRight;
	vec3_t adjustedTarget;
	float scale;

	VectorSubtract(target, wp->muzzleTrace, dirForward);
	Vec3Normalize(dirForward);
	Vec3Cross(dirForward, wp->up, dirRight);
	Vec3Normalize(dirRight);

	VectorMA(target, G_crandom() * 8.0f, dirRight, adjustedTarget);
	scale = G_crandom() * 8.0f;
	adjustedTarget[0] = ( adjustedTarget[0] + ( scale * wp->up[0] ) );
	adjustedTarget[1] = ( adjustedTarget[1] + ( scale * wp->up[1] ) );
	adjustedTarget[2] = ( adjustedTarget[2] + ( scale * wp->up[2] ) );
	VectorSubtract(adjustedTarget, wp->muzzleTrace, forward);
	Vec3Normalize(forward);
}

static void Actor_HitEnemy( actor_t *self, weaponParms *wp, float accuracy )
{
	self->missCount = 0;
	self->hitCount++;
	Actor_HitSentient(wp, self->sentient->enemy, accuracy);
}

static void Actor_MissSentient( weaponParms *wp, sentient_t *enemy )
{
	static float outerRadius = 6969.0f;
	vec3_t target;
	gentity_t *ent;
	vec3_t dirForward;
	vec3_t dirRight;
	float height;

	ent = enemy->ent;
	if ( outerRadius == 6969.0f )
	{
		float r2 = actorMaxs[1] * actorMaxs[1];
		outerRadius = sqrtf((r2 + r2) * 3.0f);
	}

	Sentient_GetEyePosition(enemy, target);
	VectorSubtract(target, wp->muzzleTrace, dirForward);
	Vec3Normalize(dirForward);
	Vec3Cross(dirForward, wp->up, dirRight);
	Vec3Normalize(dirRight);

	if ( ent->client )
	{
		int side = G_random() > 0.5 ? 1 : -1;
		float offset = (G_random() * 8.0f + 8.0f) * side;
		VectorMA(target, -(playerMaxs[0] + 1.0f), dirForward, target);
		VectorMA(target, offset, dirRight, target);
		height = Sentient_GetHeadHeight(enemy) - G_random() * 44.0f;
	}
	else
	{
		int side = G_random() > 0.5 ? 1 : -1;
		float offset = side * outerRadius;
		VectorMA(target, -(playerMaxs[0] + 1.0f), dirForward, target);
		VectorMA(target, offset, dirRight, target);
		height = G_crandom() * 12.0f;
	}

	VectorMA(target, height, wp->up, target);
	VectorSubtract(target, wp->muzzleTrace, wp->forward);
	Vec3Normalize(wp->forward);
}

void Actor_MissTarget( const weaponParms *wp, const float *target, float *forward )
{
	static float outerRadius = 6969.0f;
	vec3_t dirForward;
	vec3_t dirRight;
	vec3_t adjustedTarget;
	int side;
	float sideOffset;

	if ( outerRadius == 6969.0f )
	{
		float r2 = actorMaxs[1] * actorMaxs[1];
		outerRadius = sqrtf((r2 + r2) * 3.0f);
	}

	VectorSubtract(target, wp->muzzleTrace, dirForward);
	Vec3Normalize(dirForward);
	Vec3Cross(dirForward, wp->up, dirRight);
	Vec3Normalize(dirRight);

	side = G_random() > 0.5 ? 1 : -1;
	sideOffset = side * outerRadius;
	VectorMA(target, -(playerMaxs[0] + 1.0f), dirForward, adjustedTarget);
	VectorMA(adjustedTarget, sideOffset, dirRight, adjustedTarget);
	VectorMA(adjustedTarget, G_crandom() * 12.0f, wp->up, adjustedTarget);
	VectorSubtract(adjustedTarget, wp->muzzleTrace, forward);
	Vec3Normalize(forward);
}

static void Actor_MissEnemy( actor_t *self, weaponParms *wp )
{
	self->missCount++;
	Actor_MissSentient(wp, self->sentient->enemy);
}

static void Actor_ShootNoEnemy( actor_t *self, weaponParms *wp )
{
	VectorCopy(wp->gunForward, wp->forward);
}

static void Actor_ShootPos( actor_t *self, weaponParms *wp, float *pos )
{
	VectorSubtract(pos, wp->muzzleTrace, wp->forward);
	Vec3Normalize(wp->forward);
}

void Actor_ClampShot( actor_t *self, weaponParms *wp )
{
	float dot;
	float maxAngle = 15.0f;

	dot = DotProduct(wp->gunForward, wp->forward);
	if ( I_fabs(dot) < 0.96592f )
	{
		vec3_t planeNormal;
		vec3_t clampedDir;

		Vec3Cross(wp->gunForward, wp->forward, planeNormal);
		Vec3Normalize(planeNormal);
		RotatePointAroundVector(clampedDir, planeNormal, wp->gunForward, maxAngle);
		VectorCopy(clampedDir, wp->forward);
	}
}

void Actor_Shoot( actor_t *self, float accuracyMod, float (*posOverride)[3], int lastShot )
{
	gentity_t *ent;
	int weapon;
	weaponParms wp;
	float finalAccuracy;

	ent = self->ent;
	if ( self->lastShotTime == level.time )
	{
		return;
	}
	self->lastShotTime = level.time;

	weapon = G_GetWeaponIndexForName(SL_ConvertToString(self->weaponName));
	wp.weapDef = BG_GetWeaponDef(weapon);
	Actor_FillWeaponParms(self, &wp);

	if ( posOverride )
	{
		Actor_ShootPos(self, &wp, *posOverride);
	}
	else if ( !self->sentient->enemy )
	{
		Actor_ShootNoEnemy(self, &wp);
	}
	else
	{
		Actor_BroadcastTeamEvent(self->sentient, AI_EV_NEW_ENEMY);
		finalAccuracy = Actor_GetFinalAccuracy(self, &wp, accuracyMod);
		if ( finalAccuracy > G_random() )
		{
			Actor_HitEnemy(self, &wp, finalAccuracy);
		}
		else
		{
			Actor_MissEnemy(self, &wp);
		}
	}

	Actor_ClampShot(self, &wp);
	ent->s.weapon = (byte)weapon;

	if ( wp.weapDef->weaponType == WEAPTYPE_BULLET )
	{
		Bullet_Fire(ent, 0.0f, &wp, ent);
		if ( lastShot )
		{
			G_AddEvent(ent, EV_FIRE_WEAPON, 0);
		}
		else
		{
			G_AddEvent(ent, EV_FIRE_WEAPON_LASTSHOT, 0);
		}
	}
	else if ( wp.weapDef->weaponType == WEAPTYPE_PROJECTILE )
	{
		Weapon_RocketLauncher_Fire(ent, 0.0f, &wp);
		G_AddEvent(ent, EV_FIRE_WEAPON, 0);
	}
}

void Actor_Melee( actor_t *self )
{
	gentity_t *ent;
	int weapon;
	weaponParms wp;
	vec3_t enemyEye;

	ent = self->ent;
	if ( self->lastShotTime == level.time )
	{
		return;
	}
	self->lastShotTime = level.time;

	weapon = G_GetWeaponIndexForName(SL_ConvertToString(self->weaponName));
	wp.weapDef = BG_GetWeaponDef(weapon);
	Actor_FillWeaponParms(self, &wp);
	Actor_GetEyePosition(self, wp.muzzleTrace);

	if ( self->sentient->enemy )
	{
		Sentient_GetEyePosition(self->sentient->enemy, enemyEye);
		VectorSubtract(enemyEye, wp.muzzleTrace, wp.forward);
		Vec3Normalize(wp.forward);
	}

	ent->s.weapon = (byte)weapon;
	Weapon_Melee(self->ent, &wp, MELEE_RANGE, 0.0f, 0.0f);
}

float Sentient_GetScarinessForDistance( sentient_t *self, sentient_t *enemy, float fDist )
{
	actor_t *actor;
	int weapon;
	WeaponDef *weapDef;
	float fAccuracy;

	actor = self->ent->actor;
	if ( actor )
	{
		weapon = G_GetWeaponIndexForName(SL_ConvertToString(actor->weaponName));
		weapDef = BG_GetWeaponDef(weapon);
		return Actor_GetWeaponAccuracy(0, weapDef, fDist);
	}

	if ( fDist <= ai_playerNearRange->current.decimal )
	{
		fAccuracy = ai_playerNearAccuracy->current.decimal;
	}
	else if ( fDist >= ai_playerFarRange->current.decimal || ai_playerNearAccuracy->current.decimal == ai_playerFarAccuracy->current.decimal )
	{
		fAccuracy = ai_playerFarAccuracy->current.decimal;
	}
	else
	{
		float frac = (fDist - ai_playerNearRange->current.decimal) / (ai_playerFarRange->current.decimal - ai_playerNearRange->current.decimal);
		fAccuracy = frac * (ai_playerFarAccuracy->current.decimal - ai_playerNearAccuracy->current.decimal) + ai_playerNearAccuracy->current.decimal;
	}

	return fAccuracy * 5.0f;
}
