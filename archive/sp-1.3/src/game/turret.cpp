#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"

static const float TURRET_MIN_VISIBILITY = 0.2f;
static const float TURRET_FAST_TURN_SPEED = 360.0f;

static ALIGNED(128) TurretInfo turretInfoStore[MAX_TURRETS];

void turret_RestoreDefaultDropPitch( gentity_t *self );
void G_DeactivateTurret( gentity_t *self );

/*
==============
G_InitTurrets
==============
*/
void G_InitTurrets()
{
	for ( int i = 0; i < MAX_TURRETS; i++ )
	{
		turretInfoStore[i].inuse = qfalse;
	}

	level.turrets = turretInfoStore;
}

/*
==============
Turret_GetRemainingConvergenceTime
==============
*/
int Turret_GetRemainingConvergenceTime( const TurretInfo *turretInfo, int type )
{
	return turretInfo->convergenceTime[type] - level.time + turretInfo->targetTime;
}

/*
==============
Turret_FillWeaponParms
==============
*/
void Turret_FillWeaponParms( const gentity_t *ent, const gentity_t *activator, weaponParms *wp )
{
	float flashTag[4][3];
	vec3_t playerPos;
	vec3_t angles;
	vec3_t diff;
	float dist;

	if ( !G_DObjGetWorldTagMatrix(ent, scr_const.tag_flash, flashTag) )
	{
		Com_Error(ERR_DROP, "\x15" "Couldn't find %s on turret (entity %d, classname '%s').\n", "tag_flash", ent->s.number, SL_ConvertToString(ent->classname));
	}

	if ( activator->client )
	{
		G_GetPlayerViewOrigin(activator, playerPos);
		G_GetPlayerViewDirection(activator, wp->forward, wp->right, wp->up);

		VectorCopy(wp->forward, wp->gunForward);
		VectorSubtract(flashTag[3], playerPos, diff);

		dist = Vec3Normalize(diff);
		VectorMA(playerPos, dist, wp->forward, wp->muzzleTrace);
	}
	else
	{
		angles[1] = ent->r.currentAngles[1] + ent->s.angles2[1];
		angles[0] = ent->r.currentAngles[0] + ent->s.angles2[0];
		angles[2] = ent->r.currentAngles[2];

		AngleVectors(angles, wp->forward, wp->right, wp->up);

		VectorCopy(flashTag[0], wp->gunForward);
		VectorCopy(flashTag[3], wp->muzzleTrace);
	}
}

/*
==============
MayHitTarget
==============
*/
bool MayHitTarget( const weaponParms *weapon, const gentity_t *target, const vec3_t forward )
{
	float dist;
	vec3_t targetPos;
	vec3_t start;
	vec3_t end;
	vec3_t diff;

	VectorCopy(target->r.currentOrigin, targetPos);
	VectorCopy(weapon->muzzleTrace, start);
	VectorSubtract(targetPos, weapon->muzzleTrace, diff);
	dist = Vec3Length(diff);
	VectorMA(weapon->muzzleTrace, dist, forward, end);

	return SV_SightTraceToEntity(start, vec3_origin, vec3_origin, end, target->s.number, -1) != 0;
}

/*
==============
Fire_Lead
==============
*/
void Fire_Lead( gentity_t *ent, gentity_t *activator, qboolean bUseAccuracy )
{
	weaponParms wp;
	TurretInfo *turretInfo;
	gentity_t *attacker;
	vec3_t forward;
	vec3_t targetPos;
	vec3_t diff;
	float vis;
	float spread;
	int remainingConvergenceTime;

	attacker = activator != &g_entities[ENTITYNUM_NONE] ? activator : &g_entities[ENTITYNUM_WORLD];

	Turret_FillWeaponParms(ent, attacker, &wp);
	wp.weapDef = BG_GetWeaponDef(ent->s.weapon);
	turretInfo = ent->pTurretInfo;

	VectorCopy(turretInfo->targetPos, targetPos);

	if ( bUseAccuracy )
	{
		VectorSubtract(targetPos, wp.muzzleTrace, diff);

		if ( DotProduct(wp.forward, diff) <= 0 )
		{
			turretInfo->flags |= 0x80;
		}
		else
		{
			turretInfo->flags &= ~0x80;
		}

		vis = SV_FX_GetVisibility(wp.muzzleTrace, targetPos);
		remainingConvergenceTime = Turret_GetRemainingConvergenceTime(turretInfo, 1);

		if ( turretInfo->target && MayHitTarget(&wp, turretInfo->target, wp.forward) )
		{
			if ( remainingConvergenceTime > 0 || vis < TURRET_MIN_VISIBILITY )
			{
				Actor_MissTarget(&wp, targetPos, forward);

				if ( DotProduct(forward, wp.forward) > 0.95f )
				{
					VectorCopy(forward, wp.forward);
				}
			}
			else
			{
				Actor_HitTarget(&wp, targetPos, forward);

				if ( DotProduct(forward, wp.forward) > 0.95f )
				{
					VectorCopy(forward, wp.forward);
				}
			}
		}
	}

	if ( !wp.weapDef->weaponType )
	{
		spread = activator->client ? turretInfo->playerSpread : turretInfo->aiSpread;
		Bullet_Fire(attacker, spread, &wp, ent);
	}
	else
	{
		Weapon_RocketLauncher_Fire(ent, 0, &wp);
	}

	G_AddEvent(ent, EV_FIRE_WEAPON_MG42, attacker->s.number);
}

/*
==============
clamp_playerbehindgun
==============
*/
void clamp_playerbehindgun( gentity_t *self, gentity_t *other )
{
	vec3_t forward;
	vec3_t angles;
	vec3_t point;

	angles[0] = self->r.currentAngles[0] + self->s.angles2[0];
	angles[1] = self->r.currentAngles[1] + self->s.angles2[1];
	angles[2] = 0;

	AngleVectors(angles, forward, 0, 0);
	VectorMA(self->r.currentOrigin, -34, forward, point);
	point[2] = other->r.currentOrigin[2];

	SV_UnlinkEntity(other);
	VectorCopy(point, other->client->ps.origin);

	BG_PlayerStateToEntityState(&other->client->ps, &other->s, qtrue, PMOVE_HANDLER_SERVER);
	VectorCopy(other->client->ps.origin, other->r.currentOrigin);
	SV_LinkEntity(other);
}

/*
==============
turret_clientaim
==============
*/
void turret_clientaim( gentity_t *self, gentity_t *other )
{
	TurretInfo *pTurretInfo;
	playerState_t *ps;

	pTurretInfo = self->pTurretInfo;
	ps = &other->client->ps;

	ps->viewlocked = PLAYERVIEWLOCK_FULL;
	ps->viewlocked_entNum = self->s.number;

	self->s.angles2[0] = AngleSubtract(ps->viewangles[0], self->r.currentAngles[0]);
	self->s.angles2[0] = I_fclamp(self->s.angles2[0], pTurretInfo->arcmin[0], pTurretInfo->arcmax[0]);

	self->s.angles2[1] = AngleSubtract(ps->viewangles[1], self->r.currentAngles[1]);
	self->s.angles2[1] = I_fclamp(self->s.angles2[1], pTurretInfo->arcmin[1], pTurretInfo->arcmax[1]);

	self->s.angles2[2] = 0;

	if ( pTurretInfo->flags & 0x800 )
	{
		pTurretInfo->flags &= ~0x800;
		self->s.eFlags ^= EF_TELEPORT_BIT;
	}
}

/*
==============
turret_shoot_internal
==============
*/
void turret_shoot_internal( gentity_t *self, gentity_t *other )
{
	self->pTurretInfo->fireSndDelay = 3 * BG_GetWeaponDef(self->s.weapon)->fireTime;

	if ( other->client )
	{
		Fire_Lead(self, other, qfalse);
		other->client->ps.viewlocked = PLAYERVIEWLOCK_WEAPONJITTER;
	}
	else
	{
		Fire_Lead(self, other, self->pTurretInfo->flags & 0x40);
	}
}

/*
==============
turret_track
==============
*/
void turret_track( gentity_t *self, gentity_t *other )
{
	TurretInfo *turretInfo;
	WeaponDef *weapDef;

	turretInfo = self->pTurretInfo;

	turret_clientaim(self, other);
	clamp_playerbehindgun(self, other);

	weapDef = BG_GetWeaponDef(self->s.weapon);

	other->client->ps.viewlocked = PLAYERVIEWLOCK_FULL;
	turretInfo->fireTime -= 50;

	if ( turretInfo->fireTime <= 0 )
	{
		turretInfo->fireTime = 0;

		if ( other->client->buttons & BUTTON_ATTACK )
		{
			turretInfo->fireTime = weapDef->fireTime;
			turret_shoot_internal(self, other);
		}
	}
}

/*
==============
turret_UpdateSound
==============
*/
void turret_UpdateSound( gentity_t *self )
{
	TurretInfo *pTurretInfo;
	bool isPlayer;

	pTurretInfo = self->pTurretInfo;
	isPlayer = g_entities[self->r.ownerNum].client != NULL;

	self->s.loopSound = 0;

	if ( pTurretInfo->fireSndDelay > 0 )
	{
		if ( pTurretInfo->fireSndPlayer && isPlayer )
		{
			self->s.loopSound = pTurretInfo->fireSndPlayer;
		}
		else
		{
			self->s.loopSound = pTurretInfo->fireSnd;
		}

		pTurretInfo->fireSndDelay -= 50;

		if ( pTurretInfo->fireSndDelay <= 0 && pTurretInfo->stopSnd )
		{
			self->s.loopSound = 0;

			if ( pTurretInfo->stopSndPlayer && isPlayer )
			{
				G_PlaySoundAlias(self, pTurretInfo->stopSndPlayer);
			}
			else
			{
				G_PlaySoundAlias(self, pTurretInfo->stopSnd);
			}
		}
	}
}

/*
==============
G_ClientStopUsingTurret
==============
*/
void G_ClientStopUsingTurret( gentity_t *self )
{
	gentity_t *owner;
	TurretInfo *pTurretInfo;

	pTurretInfo = self->pTurretInfo;
	owner = &g_entities[self->r.ownerNum];

	pTurretInfo->fireSndDelay = 0;
	self->s.loopSound = 0;

	if ( pTurretInfo->prevStance != TURRET_STANCE_INVALID )
	{
		if ( pTurretInfo->prevStance == TURRET_STANCE_PRONE )
		{
			G_AddEvent(owner, EV_STANCE_FORCE_PRONE, 0);
		}
		else if ( pTurretInfo->prevStance == TURRET_STANCE_CROUCH )
		{
			G_AddEvent(owner, EV_STANCE_FORCE_CROUCH, 0);
		}
		else
		{
			G_AddEvent(owner, EV_STANCE_FORCE_STAND, 0);
		}

		pTurretInfo->prevStance = TURRET_STANCE_INVALID;
	}

	TeleportPlayer(owner, pTurretInfo->userOrigin, owner->r.currentAngles);

	owner->client->ps.eFlags &= ~EF_TURRET_ACTIVE;
	owner->client->ps.viewlocked = PLAYERVIEWLOCK_NONE;
	owner->client->ps.viewlocked_entNum = ENTITYNUM_NONE;
	owner->active = qfalse;

	G_DeactivateTurret(self);

	self->r.ownerNum = ENTITYNUM_NONE;
	pTurretInfo->flags &= ~0x800;

	Scr_Notify(self, scr_const.turretownerchange, 0);
}

/*
==============
turret_CalculateConvergenceAngularVelocity

Turn speed per axis that reaches the wanted angles in the next frame, or in the convergence time if that is later
==============
*/
void turret_CalculateConvergenceAngularVelocity( const gentity_t *self, const vec2_t desiredAngles, vec2_t fSpeed )
{
	TurretInfo *pTurretInfo;
	int remainingYawConvergenceTime;
	int remainingPitchConvergenceTime;
	int nextFrameTime;
	vec2_t fDelta;

	pTurretInfo = self->pTurretInfo;

	remainingYawConvergenceTime = Turret_GetRemainingConvergenceTime(pTurretInfo, 1);
	remainingPitchConvergenceTime = Turret_GetRemainingConvergenceTime(pTurretInfo, 0);
	nextFrameTime = self->nextthink - level.time;

	fDelta[0] = I_fabs(AngleSubtract(self->s.angles2[0], desiredAngles[0]));
	fDelta[1] = I_fabs(AngleSubtract(self->s.angles2[1], desiredAngles[1]));

	fSpeed[0] = fDelta[0] * 1000.0f / (float)nextFrameTime;
	fSpeed[1] = fDelta[1] * 1000.0f / (float)nextFrameTime;

	if ( remainingYawConvergenceTime > 0 && nextFrameTime < remainingYawConvergenceTime )
	{
		fSpeed[1] *= (float)nextFrameTime / (float)remainingYawConvergenceTime;
	}

	if ( remainingPitchConvergenceTime > 0 && nextFrameTime < remainingPitchConvergenceTime )
	{
		fSpeed[0] *= (float)nextFrameTime / (float)remainingPitchConvergenceTime;
	}
}

/*
==============
turret_think_client
==============
*/
void turret_think_client( gentity_t *self )
{
	gentity_t *owner;

	owner = &g_entities[self->r.ownerNum];

	if ( owner->active == qtrue && owner->health > 0 )
	{
		turret_track(self, owner);
		turret_UpdateSound(self);
	}
	else
	{
		G_ClientStopUsingTurret(self);
	}
}

/*
==============
turret_UpdateTargetAngles
==============
*/
qboolean turret_UpdateTargetAngles( gentity_t *self, const vec2_t desiredAngles, qboolean bManned )
{
	int i;
	vec2_t fSpeed;
	float fDelta;
	TurretInfo *pTurretInfo;
	WeaponDef *turretDef;
	qboolean bComplete;

	pTurretInfo = self->pTurretInfo;
	bComplete = qtrue;

	turret_CalculateConvergenceAngularVelocity(self, desiredAngles, fSpeed);

	if ( bManned )
	{
		turretDef = BG_GetWeaponDef(self->s.weapon);

		fSpeed[0] = I_fmin(fSpeed[0], turretDef->maxVertTurnSpeed);
		fSpeed[0] = I_fmax(fSpeed[0], turretDef->minVertTurnSpeed);
		fSpeed[1] = I_fmin(fSpeed[1], turretDef->maxHorTurnSpeed);
		fSpeed[1] = I_fmax(fSpeed[1], turretDef->minHorTurnSpeed);
	}
	else
	{
		fSpeed[0] = 200;
		fSpeed[1] = 200;
	}

	if ( pTurretInfo->flags & 0x200 && pTurretInfo->flags & 0x100 )
	{
		fSpeed[0] = TURRET_FAST_TURN_SPEED;
	}

	for ( i = 0; i < 2; i++ )
	{
		fSpeed[i] = fSpeed[i] * 0.050000001f;

		fDelta = AngleSubtract(desiredAngles[i], self->s.angles2[i]);

		if ( fDelta > fSpeed[i] )
		{
			bComplete = qfalse;
			fDelta = fSpeed[i];
		}
		else if ( fDelta < -fSpeed[i] )
		{
			bComplete = qfalse;
			fDelta = -fSpeed[i];
		}

		self->s.angles2[i] = self->s.angles2[i] + fDelta;
	}

	if ( pTurretInfo->flags & 0x200 )
	{
		if ( !(pTurretInfo->flags & 0x400) )
		{
			if ( self->s.angles2[0] > pTurretInfo->pitchCap )
			{
				self->s.angles2[2] = self->s.angles2[0] - pTurretInfo->pitchCap;
			}
			else
			{
				pTurretInfo->flags &= ~0x100;
			}
		}
		else if ( self->s.angles2[0] < pTurretInfo->pitchCap )
		{
			self->s.angles2[2] = self->s.angles2[0] - pTurretInfo->pitchCap;
		}
		else
		{
			pTurretInfo->flags &= ~0x100;
		}
	}

	return bComplete;
}

/*
==============
turret_IsFiringInternal
==============
*/
qboolean turret_IsFiringInternal( int state )
{
	return state != 0;
}

/*
==============
turret_IsFiring
==============
*/
qboolean turret_IsFiring( gentity_t *self )
{
	return turret_IsFiringInternal(self->pTurretInfo->state);
}

/*
==============
turret_SetState
==============
*/
void turret_SetState( gentity_t *self, int state )
{
	TurretInfo *pTurretInfo;

	pTurretInfo = self->pTurretInfo;

	if ( turret_IsFiring(self) != turret_IsFiringInternal(state) )
	{
		Scr_Notify(self, scr_const.turretstatechange, 0);
	}

	pTurretInfo->state = state;
}

/*
==============
turret_ClearTargetEnt
==============
*/
void turret_ClearTargetEnt( gentity_t *self )
{
	TurretInfo *pTurretInfo;

	pTurretInfo = self->pTurretInfo;
	pTurretInfo->target = NULL;
	pTurretInfo->flags &= ~0x48;

	turret_SetState(self, 0);
}

/*
==============
turret_ReturnToDefaultPos
==============
*/
qboolean turret_ReturnToDefaultPos( gentity_t *self, qboolean bManned )
{
	vec2_t desiredAngles;

	desiredAngles[0] = bManned ? 0.0f : self->pTurretInfo->dropPitch;
	desiredAngles[1] = 0;

	turret_SetState(self, 0);

	return turret_UpdateTargetAngles(self, desiredAngles, bManned);
}

/*
==============
turret_SetDefaultDropPitch
==============
*/
void turret_SetDefaultDropPitch( gentity_t *self, float pitch )
{
	self->pTurretInfo->dropPitch = pitch;
}

/*
==============
turret_shoot
==============
*/
void turret_shoot( gentity_t *self )
{
	turret_shoot_internal(self, &g_entities[self->r.ownerNum]);
}

/*
==============
turret_CanTargetPoint
==============
*/
qboolean turret_CanTargetPoint( const gentity_t *self, const vec3_t vPoint, vec3_t vSource, vec2_t localAngles )
{
	vec3_t tagFlashPos;
	vec3_t vDelta;
	vec3_t angles;
	TurretInfo *pTurretInfo;
	int i;

	if ( !G_DObjGetWorldTagPos(self, scr_const.tag_flash, tagFlashPos) )
	{
		return qfalse;
	}

	pTurretInfo = self->pTurretInfo;

	VectorSubtract(vPoint, tagFlashPos, vDelta);
	vectosignedangles(vDelta, angles);

	for ( i = 0; i < 2; i++ )
	{
		localAngles[i] = AngleSubtract(angles[i], self->r.currentAngles[i]);

		if ( localAngles[i] > pTurretInfo->arcmax[i] || localAngles[i] < pTurretInfo->arcmin[i] )
		{
			return qfalse;
		}
	}

	VectorCopy(tagFlashPos, vSource);
	return qtrue;
}

/*
==============
turret_CanTargetSentient
==============
*/
qboolean turret_CanTargetSentient( const gentity_t *self, const sentient_t *sentient, vec3_t targetPosition, vec3_t muzzlePosition, vec2_t localAngles )
{
	vec3_t tagFlashPos;
	vec3_t vDelta;
	vec3_t angles;
	TurretInfo *pTurretInfo;
	qboolean bTooLow;

	Sentient_GetEyePosition(sentient, targetPosition);

	if ( !G_DObjGetWorldTagPos(self, scr_const.tag_flash, tagFlashPos) )
	{
		return qfalse;
	}

	pTurretInfo = self->pTurretInfo;

	VectorSubtract(targetPosition, tagFlashPos, vDelta);
	vectosignedangles(vDelta, angles);

	localAngles[1] = AngleSubtract(angles[1], self->r.currentAngles[1]);

	if ( localAngles[1] > pTurretInfo->arcmax[1] || localAngles[1] < pTurretInfo->arcmin[1] )
	{
		return qfalse;
	}

	VectorCopy(tagFlashPos, muzzlePosition);

	if ( pTurretInfo->state != 1 )
	{
		VectorSubtract(sentient->ent->r.currentOrigin, tagFlashPos, vDelta);
		vDelta[2] += 2;

		localAngles[0] = AngleSubtract(vectosignedpitch(vDelta), self->r.currentAngles[0]);

		if ( localAngles[0] > pTurretInfo->arcmax[0] )
		{
			bTooLow = qtrue;
		}
		else if ( localAngles[0] < pTurretInfo->arcmin[0] )
		{
			bTooLow = qfalse;
		}
		else
		{
			VectorCopy(sentient->ent->r.currentOrigin, targetPosition);
			targetPosition[2] += 2;
			return qtrue;
		}

		localAngles[0] = AngleSubtract(angles[0], self->r.currentAngles[0]);

		if ( localAngles[0] > pTurretInfo->arcmax[0] )
		{
			if ( bTooLow )
			{
				return qfalse;
			}

			localAngles[0] = 0;
			targetPosition[2] = tagFlashPos[2];
			return qtrue;
		}

		if ( localAngles[0] < pTurretInfo->arcmin[0] )
		{
			if ( !bTooLow )
			{
				return qfalse;
			}

			localAngles[0] = 0;
			targetPosition[2] = tagFlashPos[2];
			return qtrue;
		}

		return qtrue;
	}
	else
	{
		localAngles[0] = AngleSubtract(angles[0], self->r.currentAngles[0]);

		if ( localAngles[0] > pTurretInfo->arcmax[0] )
		{
			bTooLow = qtrue;
		}
		else if ( localAngles[0] < pTurretInfo->arcmin[0] )
		{
			bTooLow = qfalse;
		}
		else
		{
			return qtrue;
		}

		VectorSubtract(sentient->ent->r.currentOrigin, tagFlashPos, vDelta);
		vDelta[2] += 2;

		localAngles[0] = AngleSubtract(vectosignedpitch(vDelta), self->r.currentAngles[0]);

		if ( localAngles[0] > pTurretInfo->arcmax[0] )
		{
			if ( bTooLow )
			{
				return qfalse;
			}

			localAngles[0] = 0;
			targetPosition[2] = tagFlashPos[2];
			return qtrue;
		}

		if ( localAngles[0] < pTurretInfo->arcmin[0] )
		{
			if ( !bTooLow )
			{
				return qfalse;
			}

			localAngles[0] = 0;
			targetPosition[2] = tagFlashPos[2];
			return qtrue;
		}

		VectorCopy(sentient->ent->r.currentOrigin, targetPosition);
		targetPosition[2] += 2;
		return qtrue;
	}
}

/*
==============
turret_aimat_vector_internal
==============
*/
static void turret_aimat_vector_internal( gentity_t *self, const vec3_t origin, qboolean bShoot, const vec2_t desiredAngles )
{
	TurretInfo *pTurretInfo;
	int remainingConvergenceTime;

	pTurretInfo = self->pTurretInfo;

	if ( bShoot )
	{
		remainingConvergenceTime = Turret_GetRemainingConvergenceTime(pTurretInfo, 1);

		switch ( pTurretInfo->state )
		{
		case 0:
			if ( level.time < pTurretInfo->targetTime + 250
			        && (I_fabs(AngleSubtract(self->s.angles2[0], desiredAngles[0])) >= 5
			            || I_fabs(AngleSubtract(self->s.angles2[1], desiredAngles[1])) >= 5) )
			{
				break;
			}

			turret_SetState(self, 2);

		case 2:
			if ( remainingConvergenceTime < 0 )
			{
				turret_SetState(self, 1);
			}
			break;
		}
	}
	else
	{
		turret_SetState(self, 0);
	}

	pTurretInfo->flags |= 0x40;
	VectorCopy(origin, pTurretInfo->targetPos);
}

/*
==============
turret_aimat_vector
==============
*/
qboolean turret_aimat_vector( gentity_t *self, const vec3_t origin, qboolean bShoot, vec2_t desiredAngles )
{
	vec3_t vSource;

	if ( !turret_CanTargetPoint(self, origin, vSource, desiredAngles) )
	{
		self->pTurretInfo->flags &= ~0x40;
		return qfalse;
	}

	turret_aimat_vector_internal(self, origin, bShoot, desiredAngles);
	return qtrue;
}

/*
==============
turret_SetTargetEnt
==============
*/
void turret_SetTargetEnt( gentity_t *self, gentity_t *ent )
{
	TurretInfo *pTurretInfo;

	pTurretInfo = self->pTurretInfo;

	if ( pTurretInfo->target != ent )
	{
		pTurretInfo->target = ent;
		pTurretInfo->targetTime = level.time;
		pTurretInfo->flags &= ~8;
	}
}

/*
==============
turret_aimat_Sentient_Internal

Before the convergence time is over the turret aims at a point beside the enemy that closes in on them
==============
*/
static qboolean turret_aimat_Sentient_Internal( gentity_t *self, sentient_t *enemy, qboolean bShoot, int missTime, vec2_t desiredAngles )
{
	vec3_t origin;
	TurretInfo *pTurretInfo;
	float tagMat[4][3];
	vec2_t right;
	vec3_t targetPosition;
	vec3_t muzzlePosition;
	float scale;

	turret_SetTargetEnt(self, enemy->ent);

	if ( !turret_CanTargetSentient(self, enemy, targetPosition, muzzlePosition, desiredAngles) )
	{
		return qfalse;
	}

	pTurretInfo = self->pTurretInfo;

	if ( Turret_GetRemainingConvergenceTime(pTurretInfo, 1) > 0 )
	{
		if ( !(pTurretInfo->flags & 8) )
		{
			vec3_t missTarget;

			pTurretInfo->flags |= 8;

			if ( !G_DObjGetWorldTagMatrix(self, scr_const.tag_aim, tagMat) )
			{
				return qfalse;
			}

			right[0] = targetPosition[1] - tagMat[3][1];
			right[1] = tagMat[3][0] - targetPosition[0];
			Vec2Normalize(right);

			Vec2Scale(right, 63, right);

			if ( tagMat[0][0] * right[0] + tagMat[0][1] * right[1] >= 0 )
			{
				Vector2Add(targetPosition, right, missTarget);
			}
			else
			{
				Vector2Subtract(targetPosition, right, missTarget);
			}

			missTarget[2] = enemy->ent->r.currentOrigin[2];

			if ( turret_aimat_vector(self, missTarget, bShoot, desiredAngles) )
			{
				VectorSubtract(missTarget, targetPosition, pTurretInfo->missOffsetNormalized);
				Vec3Normalize(pTurretInfo->missOffsetNormalized);
				return qtrue;
			}

			missTarget[2] = targetPosition[2];

			if ( turret_aimat_vector(self, missTarget, bShoot, desiredAngles) )
			{
				VectorSet(pTurretInfo->missOffsetNormalized, missTarget[0] - targetPosition[0], missTarget[1] - targetPosition[1], 0);
				Vec3Normalize(pTurretInfo->missOffsetNormalized);
				return qtrue;
			}

			VectorClear(pTurretInfo->missOffsetNormalized);
		}
		else
		{
			vec3_t missTarget;

			scale = (float)(pTurretInfo->targetTime - level.time + missTime) / missTime * 30.0f;

			VectorScale(pTurretInfo->missOffsetNormalized, scale, origin);
			VectorScale(pTurretInfo->missOffsetNormalized, 33, missTarget);
			VectorAdd(missTarget, origin, origin);
			VectorAdd(origin, targetPosition, missTarget);

			if ( turret_aimat_vector(self, missTarget, bShoot, desiredAngles) )
			{
				return qtrue;
			}
		}
	}

	turret_aimat_vector_internal(self, targetPosition, bShoot, desiredAngles);
	return qtrue;
}

/*
==============
turret_aimat_Sentient
==============
*/
qboolean turret_aimat_Sentient( gentity_t *self, sentient_t *enemy, qboolean bShoot, int missTime )
{
	vec2_t desiredAngles;

	if ( !turret_aimat_Sentient_Internal(self, enemy, bShoot, missTime, desiredAngles) )
	{
		return qfalse;
	}

	turret_UpdateTargetAngles(self, desiredAngles, qtrue);
	return qtrue;
}

/*
==============
turret_aimat_Ent
==============
*/
qboolean turret_aimat_Ent( gentity_t *self, gentity_t *ent, qboolean bShoot )
{
	vec2_t desiredAngles;

	turret_SetTargetEnt(self, ent);

	if ( turret_aimat_vector(self, ent->r.currentOrigin, bShoot, desiredAngles) )
	{
		turret_UpdateTargetAngles(self, desiredAngles, qtrue);
		return qtrue;
	}

	return qfalse;
}

/*
==============
turret_SightTrace

Nonzero when the line is blocked
==============
*/
int turret_SightTrace( const vec3_t start, const vec3_t end, int passEnt1, int passEnt2 )
{
	int hitNum;
	float vis;

	hitNum = 0;
	SV_SightTrace(&hitNum, start, vec3_origin, vec3_origin, end, passEnt1, passEnt2, CONTENTS_SOLID | CONTENTS_FOILAGE | CONTENTS_SKY | CONTENTS_AI_NOSIGHT | CONTENTS_UNKNOWN);

	if ( !hitNum )
	{
		vis = SV_FX_GetVisibility(start, end);

		if ( vis < TURRET_MIN_VISIBILITY )
		{
			return 1;
		}
	}

	return hitNum;
}

/*
==============
turret_isTargetVisable
==============
*/
static qboolean turret_isTargetVisable( gentity_t *self, const gentity_t *target, float *distSqr )
{
	TurretInfo *turretInfo;
	float distSquared;
	vec3_t angles;
	vec3_t flashOrigin;
	vec3_t targetOrigin;

	turretInfo = self->pTurretInfo;

	if ( target->client && G_IsPlayerDrivingVehicle(target) )
	{
		return qfalse;
	}

	distSquared = Vec3DistanceSq(self->r.currentOrigin, target->r.currentOrigin);

	if ( distSquared >= turretInfo->maxRangeSquared )
	{
		return qfalse;
	}

	if ( target->sentient )
	{
		if ( !turret_CanTargetSentient(self, target->sentient, targetOrigin, flashOrigin, angles) )
		{
			return qfalse;
		}

		Sentient_GetEyePosition(target->sentient, targetOrigin);
	}
	else
	{
		if ( !turret_CanTargetPoint(self, target->r.currentOrigin, flashOrigin, angles) )
		{
			return qfalse;
		}

		VectorCopy(target->r.currentOrigin, targetOrigin);
	}

	if ( turret_SightTrace(flashOrigin, targetOrigin, self->s.number, target->s.number) )
	{
		return qfalse;
	}

	if ( distSqr )
	{
		*distSqr = distSquared;
	}

	return qtrue;
}

/*
==============
turret_findBestTarget

Checks one more sentient of the enemy team per call
==============
*/
sentient_t *turret_findBestTarget( gentity_t *self )
{
	TurretInfo *turretInfo;
	float distSqr;
	int teamFlags;
	sentient_t *enemy;
	sentient_t *sentient;

	turretInfo = self->pTurretInfo;
	enemy = NULL;

	if ( turretInfo->flags & 0x40 && turretInfo->target && turretInfo->target->sentient )
	{
		if ( level.time <= turretInfo->targetTime + 4000 )
		{
			return turretInfo->target->sentient;
		}

		enemy = turretInfo->target->sentient;

		if ( enemy->bIgnoreMe || !turret_isTargetVisable(self, enemy->ent, &distSqr) )
		{
			enemy = NULL;
		}
	}

	teamFlags = 1 << Sentient_EnemyTeam(turretInfo->eTeam);

	if ( turretInfo->prevSentTarget > -1 )
	{
		sentient = Sentient_NextSentient(&level.sentients[turretInfo->prevSentTarget], teamFlags);
	}
	else
	{
		sentient = Sentient_FirstSentient(teamFlags);
	}

	if ( sentient )
	{
		turretInfo->prevSentTarget = sentient - level.sentients;

		if ( !sentient->bIgnoreMe && turret_isTargetVisable(self, sentient->ent, &distSqr) )
		{
			if ( !enemy || Vec3DistanceSq(self->r.currentOrigin, enemy->ent->r.currentOrigin) > distSqr )
			{
				return sentient;
			}
			else
			{
				return enemy;
			}
		}
		return enemy;
	}
	else
	{
		turretInfo->prevSentTarget = -1;
		return enemy;
	}
}

/*
==============
turret_think_auto_nonai
==============
*/
void turret_think_auto_nonai( gentity_t *self )
{
	TurretInfo *pTurretInfo;
	sentient_t *enemy;
	gentity_t *ent;
	vec2_t desiredAngles;

	pTurretInfo = self->pTurretInfo;
	enemy = turret_findBestTarget(self);
	ent = pTurretInfo->manualTarget;

	if ( enemy )
	{
		int convTime = pTurretInfo->convergenceTime[1];
		if ( turret_aimat_Sentient_Internal(self, enemy, qtrue, convTime, desiredAngles) )
		{
			turret_UpdateTargetAngles(self, desiredAngles, qtrue);
			return;
		}

		if ( ent == enemy->ent )
		{
			ent = NULL;
		}
	}

	if ( ent )
	{
		if ( ent->sentient )
		{
			if ( turret_isTargetVisable(self, ent, NULL) && turret_aimat_Sentient(self, ent->sentient, qtrue, pTurretInfo->convergenceTime[1]) )
			{
				return;
			}
		}
		else if ( turret_aimat_Ent(self, ent, qtrue) )
		{
			return;
		}
	}

	turret_ClearTargetEnt(self);
	turret_ReturnToDefaultPos(self, qtrue);
}

/*
==============
turret_think_auto

Returns false when the actor should leave the turret
==============
*/
static qboolean turret_think_auto( gentity_t *self, actor_t *actor )
{
	TurretInfo *pTurretInfo;
	gentity_t *target_ent;
	sentient_t *target_sentient;
	sentient_t *enemy;
	sentient_info_t *pEnemyInfo;
	sentient_info_t *pDetachInfo;
	vec3_t source;
	vec3_t target;
	float distSquared;
	vec3_t vForward;
	qboolean bInfront;
	bool bCheckDetach;
	vec2_t desiredAngles;

	pTurretInfo = self->pTurretInfo;

	if ( !(pTurretInfo->flags & 0x20) || pTurretInfo->originError[0] != 0 || pTurretInfo->originError[1] != 0 || pTurretInfo->originError[2] != 0 )
	{
		turret_ReturnToDefaultPos(self, qfalse);
		return qtrue;
	}

	enemy = Actor_GetTargetSentient(actor);

	if ( pTurretInfo->flags & 0x10 && pTurretInfo->detachSentient )
	{
		enemy = pTurretInfo->detachSentient;
	}

	target_ent = pTurretInfo->manualTarget;

	if ( !enemy )
	{
		pEnemyInfo = NULL;

		if ( pTurretInfo->detachSentient && actor->sentientInfo[pTurretInfo->detachSentient - level.sentients].attackTime <= level.time )
		{
			pTurretInfo->detachSentient = NULL;
		}

		Actor_CanAttackAll(actor);
	}
	else
	{
		pEnemyInfo = &actor->sentientInfo[enemy - level.sentients];
		pEnemyInfo->attackTime = level.time + 2000;

		VectorSubtract(enemy->ent->r.currentOrigin, self->r.currentOrigin, target);
		distSquared = Vec3LengthSq(target);

		if ( enemy->bIgnoreMe || !( distSquared < pTurretInfo->maxRangeSquared ) )
		{
			pEnemyInfo = NULL;
		}
		else
		{
			if ( pEnemyInfo->VisCache.bVisible && turret_aimat_Sentient(self, enemy, qtrue, pTurretInfo->convergenceTime[1]) )
			{
				pTurretInfo->flags &= ~0x10;
				pEnemyInfo->attackTime = 0;
				return qtrue;
			}

			bCheckDetach = level.time - actor->iStateTime >= 1000;

			if ( bCheckDetach )
			{
				AngleVectors(self->r.currentAngles, vForward, 0, 0);
				bInfront = target[0] * vForward[0] + target[1] * vForward[1] + target[2] * vForward[2] >= 0;

				if ( !pTurretInfo->detachSentient
				        || (pTurretInfo->detachSentient != enemy
				            && actor->sentientInfo[pTurretInfo->detachSentient - level.sentients].attackTime <= level.time) )
				{
					if ( (pEnemyInfo->VisCache.bVisible || !bInfront)
					        && level.time - pEnemyInfo->lastKnownPosTime < pTurretInfo->suppressTime
					        && Vec2DistanceSq(enemy->ent->r.currentOrigin, pEnemyInfo->vLastKnownPos) < 4096 )
					{
						Sentient_GetEyePosition(actor->sentient, source);
						Sentient_GetEyePosition(enemy, target);

						if ( !turret_SightTrace(source, target, actor->ent->s.number, enemy->ent->s.number) )
						{
							pTurretInfo->detachSentient = enemy;
							bCheckDetach = false;

							if ( distSquared < 65536 )
							{
								pEnemyInfo->attackTime = 0;
							}
						}
					}
				}

				if ( bCheckDetach && pTurretInfo->detachSentient )
				{
					pDetachInfo = &actor->sentientInfo[pTurretInfo->detachSentient - level.sentients];

					if ( level.time - pDetachInfo->lastKnownPosTime < pTurretInfo->suppressTime
					        && Vec2DistanceSq(pTurretInfo->detachSentient->ent->r.currentOrigin, pDetachInfo->vLastKnownPos) < 4096 )
					{
						Sentient_GetEyePosition(actor->sentient, source);
						Sentient_GetEyePosition(pTurretInfo->detachSentient, target);

						if ( turret_SightTrace(source, target, actor->ent->s.number, pTurretInfo->detachSentient->ent->s.number) )
						{
							pTurretInfo->detachSentient = NULL;
						}
						else if ( pTurretInfo->detachSentient == enemy )
						{
							if ( pTurretInfo->flags & 0x10 || !bInfront || turret_ReturnToDefaultPos(self, qtrue) )
							{
								pEnemyInfo->attackTime = 0;
								return qfalse;
							}

							if ( distSquared < 65536 )
							{
								pEnemyInfo->attackTime = 0;
							}

							return qtrue;
						}
					}
					else
					{
						pTurretInfo->detachSentient = NULL;
					}
				}
			}
		}

		if ( target_ent == enemy->ent )
		{
			target_ent = NULL;
		}
	}

	if ( pTurretInfo->target && pTurretInfo->target->sentient )
	{
		target_sentient = pTurretInfo->target->sentient;
		pEnemyInfo = &actor->sentientInfo[target_sentient - level.sentients];

		if ( !target_sentient->bIgnoreMe && level.time - pEnemyInfo->lastKnownPosTime < pTurretInfo->suppressTime )
		{
			Vector2Copy(pEnemyInfo->vLastKnownPos, target);

			if ( pTurretInfo->flags & 0x40 )
			{
				target[2] = pTurretInfo->targetPos[2];
			}
			else
			{
				target[2] = pEnemyInfo->vLastKnownPos[2] + 32;
			}

			if ( turret_aimat_vector(self, target, qtrue, desiredAngles) )
			{
				turret_UpdateTargetAngles(self, desiredAngles, qtrue);
				pEnemyInfo->attackTime = 0;

				if ( pTurretInfo->detachSentient == target_sentient )
				{
					pTurretInfo->detachSentient = NULL;
				}

				return qtrue;
			}
		}
		else
		{
			pEnemyInfo->lastKnownPosTime = 0;
		}
	}
	else if ( pEnemyInfo )
	{
		pEnemyInfo->lastKnownPosTime = 0;
	}

	if ( target_ent && Vec3DistanceSq(target_ent->r.currentOrigin, self->r.currentOrigin) < pTurretInfo->maxRangeSquared )
	{
		target_sentient = target_ent->sentient;

		if ( !target_sentient )
		{
			if ( turret_aimat_Ent(self, target_ent, qtrue) )
			{
				return qtrue;
			}
		}
		else if ( actor->sentientInfo[target_sentient - level.sentients].VisCache.bVisible
		          && turret_aimat_Sentient(self, target_sentient, qtrue, pTurretInfo->convergenceTime[1]) )
		{
			return qtrue;
		}
	}

	if ( !pEnemyInfo || !pEnemyInfo->VisCache.bVisible )
	{
		turret_ClearTargetEnt(self);
	}

	turret_ReturnToDefaultPos(self, qtrue);
	return qtrue;
}

/*
==============
turret_think_manual
==============
*/
qboolean turret_think_manual( gentity_t *self, actor_t *actor )
{
	TurretInfo *pTurretInfo;
	sentient_t *enemy;
	gentity_t *ent;
	qboolean bShoot;

	pTurretInfo = self->pTurretInfo;

	if ( actor )
	{
		if ( !(pTurretInfo->flags & 0x20) || pTurretInfo->originError[0] != 0 || pTurretInfo->originError[1] != 0 || pTurretInfo->originError[2] != 0 )
		{
			turret_ReturnToDefaultPos(self, qfalse);
			return qtrue;
		}

		if ( pTurretInfo->detachSentient )
		{
			return turret_think_auto(self, actor);
		}

		enemy = Actor_GetTargetSentient(actor);

		if ( enemy
		        && Vec3DistanceSq(enemy->ent->r.currentOrigin, self->r.currentOrigin) < pTurretInfo->maxRangeSquared
		        && Vec3DistanceSq(enemy->ent->r.currentOrigin, actor->ent->r.currentOrigin) < 65536 )
		{
			return turret_think_auto(self, actor);
		}

		pTurretInfo->flags &= ~0x10;

		if ( !enemy )
		{
			Actor_CanAttackAll(actor);
		}
		else
		{
			actor->sentientInfo[enemy - level.sentients].attackTime = level.time + 2000;
		}
	}

	bShoot = (pTurretInfo->flags & 4) != 0;
	ent = pTurretInfo->manualTarget;

	if ( ent && Vec3DistanceSq(self->r.currentOrigin, ent->r.currentOrigin) < pTurretInfo->maxRangeSquared )
	{
		if ( !ent->sentient )
		{
			turret_aimat_Ent(self, ent, bShoot);
			return qtrue;
		}

		if ( turret_aimat_Sentient(self, ent->sentient, bShoot, 0) )
		{
			return qtrue;
		}
	}

	if ( actor && ent )
	{
		turret_ReturnToDefaultPos(self, qtrue);
		return qtrue;
	}

	turret_ClearTargetEnt(self);
	return qtrue;
}

/*
==============
turret_think_init
==============
*/
void turret_think_init( gentity_t *self )
{
	self->handler = ENT_HANDLER_TURRET;
	self->nextthink = level.time + 50;
	self->s.angles2[2] = 0;

	if ( self->tagInfo )
	{
		G_GeneralLink(self);
	}

	turret_RestoreDefaultDropPitch(self);
}

/*
==============
turret_RestoreDefaultDropPitch
==============
*/
void turret_RestoreDefaultDropPitch( gentity_t *self )
{
	const int numSteps = 30;
	TurretInfo *pTurretInfo;
	DObjAnimMat *aimMtx;
	DObjAnimMat *weaponMtx;
	float baseMtx[4][3];
	float mtx[3][3];
	vec3_t angles;
	vec3_t dir;
	vec3_t transDir;
	vec3_t start;
	vec3_t end;
	trace_t trace;
	int i;

	pTurretInfo = self->pTurretInfo;

	aimMtx = G_DObjGetLocalTagMatrix(self, scr_const.tag_aim);

	if ( !aimMtx )
	{
		return;
	}

	weaponMtx = G_DObjGetLocalTagMatrix(self, scr_const.tag_butt);

	if ( !weaponMtx )
	{
		return;
	}

	AnglesToAxis(self->r.currentAngles, baseMtx);
	VectorCopy(self->r.currentOrigin, baseMtx[3]);
	VectorSubtract(weaponMtx->trans, aimMtx->trans, dir);
	MatrixTransformVector43(aimMtx->trans, baseMtx, start);

	for ( i = 0; i <= numSteps; i++ )
	{
		angles[0] = i * (-90.0f / numSteps);
		angles[1] = 0;
		angles[2] = 0;

		AnglesToAxis(angles, mtx);
		MatrixTransformVector(dir, mtx, transDir);
		VectorAdd(aimMtx->trans, transDir, transDir);
		MatrixTransformVector43(transDir, baseMtx, end);

		G_LocationalTrace(&trace, start, end, self->s.number, CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_SKY | CONTENTS_UNKNOWN, bulletPriorityMap);

		if ( trace.fraction < 1.0f )
		{
			pTurretInfo->dropPitch = angles[0] + self->s.angles2[0];
			return;
		}
	}
}

/*
==============
turret_think
==============
*/
void turret_think( gentity_t *self )
{
	gentity_t *owner;
	actor_t *ownerActor;
	TurretInfo *pTurretInfo;

	pTurretInfo = self->pTurretInfo;
	self->nextthink = level.time + 50;
	self->s.angles2[2] = 0;

	if ( self->tagInfo )
	{
		G_GeneralLink(self);
	}

	owner = &g_entities[self->r.ownerNum];

	if ( owner->client )
	{
		return;
	}

	turret_UpdateSound(self);

	if ( pTurretInfo->flags & 2 && !(pTurretInfo->flags & 1) )
	{
		turret_think_auto_nonai(self);
		return;
	}

	ownerActor = owner->actor;

	if ( ownerActor && ownerActor->eState[0] != AIS_TURRET )
	{
		ownerActor = NULL;
	}

	if ( !ownerActor )
	{
		if ( pTurretInfo->flags & 1 )
		{
			turret_ReturnToDefaultPos(self, qfalse);
			return;
		}
	}
	else if ( pTurretInfo->flags & 2 )
	{
		if ( !turret_think_auto(self, ownerActor) )
		{
			Actor_StopUseTurret(ownerActor);
		}

		return;
	}

	if ( !turret_think_manual(self, ownerActor) && ownerActor )
	{
		Actor_StopUseTurret(ownerActor);
	}
}

/*
==============
Actor_IsTurretCloserThenCurrent

True when the current turret is the nearer one, against what the name says
==============
*/
bool Actor_IsTurretCloserThenCurrent( actor_t *actor, gentity_t *turret )
{
	float toCurrentTurret;
	float toOtherTurret;

	toOtherTurret = Vec2DistanceSq(actor->ent->r.currentOrigin, turret->r.currentOrigin);
	toCurrentTurret = Vec2DistanceSq(actor->ent->r.currentOrigin, actor->pTurret->r.currentOrigin);

	return toCurrentTurret < toOtherTurret;
}

/*
==============
turret_canuse_auto
==============
*/
static qboolean turret_canuse_auto( gentity_t *self, actor_t *actor )
{
	sentient_t *enemy;
	sentient_info_t *pEnemyInfo;
	TurretInfo *pTurretInfo;
	vec3_t source;
	vec2_t localAngles;
	vec3_t origin;

	pTurretInfo = self->pTurretInfo;

	if ( Actor_IsUsingTurret(actor) && actor->pTurret != self && !Actor_IsTurretCloserThenCurrent(actor, self) )
	{
		return qfalse;
	}

	enemy = Actor_GetTargetSentient(actor);

	if ( !enemy )
	{
		return qtrue;
	}

	pEnemyInfo = &actor->sentientInfo[enemy - level.sentients];

	if ( level.time - pEnemyInfo->lastKnownPosTime >= pTurretInfo->suppressTime )
	{
		return qtrue;
	}

	VectorSubtract(enemy->ent->r.currentOrigin, self->r.currentOrigin, source);

	if ( Vec3LengthSq(source) >= pTurretInfo->maxRangeSquared )
	{
		return qtrue;
	}

	if ( Vec2DistanceSq(enemy->ent->r.currentOrigin, pEnemyInfo->vLastKnownPos) >= 4096 )
	{
		return qtrue;
	}

	if ( pEnemyInfo->VisCache.bVisible )
	{
		{
			vec3_t eyePos;
			Sentient_GetEyePosition(enemy, eyePos);
		}
		{
			vec3_t target;
			if ( turret_CanTargetSentient(self, enemy, target, source, localAngles) )
			{
				return qtrue;
			}
		}
	}
	else
	{
		vec3_t vForward;

		AngleVectors(self->r.currentAngles, vForward, 0, 0);

		if ( DotProduct(vForward, source) >= 0 )
		{
			return qtrue;
		}
	}

	if ( !G_DObjGetWorldTagPos(self, scr_const.tag_weapon, origin) )
	{
		return qfalse;
	}

	source[0] = origin[0];
	source[1] = origin[1];

	if ( !G_DObjGetWorldTagPos(self, scr_const.tag_aim, origin) )
	{
		return qfalse;
	}

	source[2] = origin[2];

	localAngles[0] = source[0] - origin[0];
	localAngles[1] = source[1] - origin[1];
	Vec2Normalize(localAngles);

	source[0] = localAngles[0] * 30 + source[0];
	source[1] = localAngles[1] * 30 + source[1];

	Sentient_GetEyePosition(enemy, origin);

	return turret_SightTrace(source, origin, actor->ent->s.number, enemy->ent->s.number) != 0;
}

/*
==============
turret_canuse_manual
==============
*/
qboolean turret_canuse_manual( gentity_t *self, actor_t *actor )
{
	sentient_t *enemy;

	enemy = Actor_GetTargetSentient(actor);

	if ( !enemy )
	{
		return qtrue;
	}

	if ( Vec3DistanceSq(enemy->ent->r.currentOrigin, actor->ent->r.currentOrigin) >= 65536 )
	{
		return qtrue;
	}

	return turret_canuse_auto(self, actor);
}

/*
==============
turret_canuse
==============
*/
qboolean turret_canuse( actor_t *actor, gentity_t *pTurret )
{
	TurretInfo *pTurretInfo;

	pTurretInfo = pTurret->pTurretInfo;

	if ( Actor_IsUsingTurret(actor) && actor->pTurret == pTurret )
	{
		return qtrue;
	}

	if ( pTurret->active )
	{
		return qfalse;
	}

	if ( pTurretInfo->flags & 2 )
	{
		return turret_canuse_auto(pTurret, actor);
	}

	return turret_canuse_manual(pTurret, actor);
}

/*
==============
turret_controller
==============
*/
void turret_controller( const gentity_t *self, int *partBits )
{
	vec3_t angles;
	DObj *obj;

	angles[1] = self->s.angles2[1];
	angles[0] = self->s.angles2[0] - self->s.angles2[2];
	angles[2] = 0;

	obj = Com_GetServerDObj(self->s.number);

	DObjSetControlTagAngles(obj, partBits, scr_const.tag_aim, angles);
	DObjSetControlTagAngles(obj, partBits, scr_const.tag_aim_animated, angles);

	angles[0] = self->s.angles2[2];
	angles[1] = 0;

	DObjSetControlTagAngles(obj, partBits, scr_const.tag_flash, angles);
}

/*
==============
SP_turret_XAnimPrecache
==============
*/
void SP_turret_XAnimPrecache( ScriptFunctions *functions, const char *classname )
{
	const char *weaponinfoname;
	int weaponslot;
	WeaponDef *weapDef;

	G_SpawnString("weaponinfo", "", &weaponinfoname);
	weaponslot = G_GetWeaponIndexForName(weaponinfoname);

	if ( !weaponslot )
	{
		Com_Error(ERR_DROP, "\x15" "could not find weapon info '%s' for %s", weaponinfoname, classname);
	}

	weapDef = BG_GetWeaponDef(weaponslot);

	if ( weapDef->weaponClass != WEAPCLASS_TURRET )
	{
		Com_Error(ERR_DROP, "\x15" "weapClass in weapon info '%s' for %s must be 'turret'", weaponinfoname, classname);
	}

	if ( *weapDef->script )
	{
		GScr_SetSingleAnimScript(functions, &g_scr_data.anim.weapons[weaponslot], weapDef->script);
	}
	else
	{
		g_scr_data.anim.weapons[weaponslot].func = 0;
		g_scr_data.anim.weapons[weaponslot].name = 0;
	}
}

/*
==============
turret_behind
==============
*/
qboolean turret_behind( gentity_t *self, gentity_t *other )
{
	TurretInfo *pTurretInfo;
	vec3_t dir;
	vec3_t forward;
	float minYaw;
	float yawSpan;
	float centerYaw;
	float dot;
	float angle;

	pTurretInfo = self->pTurretInfo;

	minYaw = self->r.currentAngles[1] + pTurretInfo->arcmin[1];
	yawSpan = (I_fabs(pTurretInfo->arcmin[1]) + I_fabs(pTurretInfo->arcmax[1])) * 0.5f;
	centerYaw = AngleNormalize180(minYaw + yawSpan);

	YawVectors(centerYaw, forward, 0);
	Vec3Normalize(forward);

	VectorSubtract(self->r.currentOrigin, other->r.currentOrigin, dir);
	dir[2] = 0;

	Vec3Normalize(dir);

	dot = DotProduct(forward, dir);
	angle = Q_acos(dot) * DEGINRAD;

	if ( angle > yawSpan )
	{
		return qfalse;
	}

	return qtrue;
}

/*
==============
G_FreeTurret
==============
*/
void G_FreeTurret( gentity_t *self )
{
	gentity_t *owner;

	owner = &g_entities[self->r.ownerNum];

	if ( owner->client )
	{
		G_ClientStopUsingTurret(self);
	}
	else if ( owner->actor )
	{
		Actor_StopUseTurret(owner->actor);
	}

	G_DeactivateTurret(self);

	self->pTurretInfo->inuse = qfalse;
	self->pTurretInfo = NULL;
}

/*
==============
G_IsTurretUsable
==============
*/
qboolean G_IsTurretUsable( gentity_t *self, gentity_t *owner )
{
	if ( !(self->pTurretInfo->flags & 0x1000) )
	{
		return qfalse;
	}

	if ( self->active || !self->pTurretInfo )
	{
		return qfalse;
	}

	if ( !turret_behind(self, owner) )
	{
		return qfalse;
	}

	if ( owner->client->ps.grenadeTimeLeft )
	{
		return qfalse;
	}

	if ( owner->client->ps.groundEntityNum == ENTITYNUM_NONE )
	{
		return qfalse;
	}

	return qtrue;
}

/*
==============
G_DeactivateTurret
==============
*/
void G_DeactivateTurret( gentity_t *self )
{
	if ( self->active == qtrue && Scr_IsSystemActive(1) )
	{
		Scr_Notify(self, scr_const.turret_deactivate, 0);
	}

	self->active = qfalse;
}

/*
==============
turret_use
==============
*/
void turret_use( gentity_t *self, gentity_t *owner, gentity_t *activator )
{
	TurretInfo *pTurretInfo;
	playerState_t *ps;

	pTurretInfo = self->pTurretInfo;
	ps = &owner->client->ps;

	owner->active = qtrue;
	self->active = qtrue;
	self->r.ownerNum = owner->s.number;

	ps->viewlocked = PLAYERVIEWLOCK_FULL;
	ps->viewlocked_entNum = self->s.number;

	pTurretInfo->flags |= 0x800;
	pTurretInfo->arcmin[1] = pTurretInfo->initialYawmin;
	pTurretInfo->arcmax[1] = pTurretInfo->initialYawmax;

	VectorCopy(owner->r.currentOrigin, pTurretInfo->userOrigin);

	if ( ps->pm_flags & PMF_PRONE )
		pTurretInfo->prevStance = TURRET_STANCE_PRONE;
	else if ( ps->pm_flags & PMF_DUCKED )
		pTurretInfo->prevStance = TURRET_STANCE_CROUCH;
	else
		pTurretInfo->prevStance = TURRET_STANCE_STAND;

	if ( pTurretInfo->stance == TURRET_STANCE_PRONE )
	{
		ps->eFlags |= EF_TURRET_PRONE;
		ps->eFlags &= ~EF_TURRET_DUCK;
	}
	else if ( pTurretInfo->stance == TURRET_STANCE_CROUCH )
	{
		ps->eFlags |= EF_TURRET_DUCK;
		ps->eFlags &= ~EF_TURRET_PRONE;
	}
	else
	{
		ps->eFlags |= EF_TURRET_ACTIVE;
	}

	// start from where the player looks, inside the arc of the gun
	self->s.angles2[PITCH] = AngleSubtract(ps->viewangles[PITCH], self->r.currentAngles[PITCH]);
	self->s.angles2[PITCH] = I_fclamp(self->s.angles2[PITCH], pTurretInfo->arcmin[PITCH], pTurretInfo->arcmax[PITCH]);
	self->s.angles2[YAW] = AngleSubtract(ps->viewangles[YAW], self->r.currentAngles[YAW]);
	self->s.angles2[YAW] = I_fclamp(self->s.angles2[YAW], pTurretInfo->arcmin[YAW], pTurretInfo->arcmax[YAW]);
	self->s.angles2[ROLL] = 0;

	ps->viewAngleClampRange[PITCH] = AngleSubtract(pTurretInfo->arcmax[PITCH], pTurretInfo->arcmin[PITCH]) * 0.5f;
	ps->viewAngleClampBase[PITCH] = self->r.currentAngles[PITCH] + pTurretInfo->arcmax[PITCH];
	ps->viewAngleClampBase[PITCH] = AngleNormalize360Accurate(ps->viewAngleClampBase[PITCH] - ps->viewAngleClampRange[PITCH]);
	ps->viewAngleClampRange[YAW] = AngleSubtract(pTurretInfo->arcmax[YAW], pTurretInfo->arcmin[YAW]) * 0.5f;
	ps->viewAngleClampBase[YAW] = self->r.currentAngles[YAW] + pTurretInfo->arcmax[YAW];
	ps->viewAngleClampBase[YAW] = AngleNormalize360Accurate(ps->viewAngleClampBase[YAW] - ps->viewAngleClampRange[YAW]);

	Scr_Notify(self, scr_const.turretownerchange, 0);
}

/*
==============
G_SpawnTurret
==============
*/
void G_SpawnTurret( gentity_t *self, const char *weaponinfoname )
{
	WeaponDef *weapDef;
	TurretInfo *turretInfo = NULL;
	int i;
	float convergenceTime;
	float suppressTime;
	float maxRange;

	for ( i = 0; i < MAX_TURRETS; i++ )
	{
		turretInfo = &turretInfoStore[i];

		if ( !turretInfo->inuse )
		{
			break;
		}
	}

	if ( i == MAX_TURRETS )
	{
		Com_Error(ERR_DROP, "\x15" "G_SpawnTurret: max number of turrets (%d) exceeded", i);
	}

	memset(turretInfo, 0, sizeof(*turretInfo));
	self->pTurretInfo = turretInfo;
	turretInfo->inuse = qtrue;

	self->s.weapon = G_GetWeaponIndexForName(weaponinfoname);

	if ( !self->s.weapon )
	{
		Com_Error(ERR_DROP, "\x15" "bad weaponinfo '%s' specified for turret", weaponinfoname);
	}

	weapDef = BG_GetWeaponDef(self->s.weapon);

	if ( !level.initializing && !IsItemRegistered(self->s.weapon) )
	{
		Scr_Error(va("turret '%s' not precached", weaponinfoname));
	}

	if ( *weapDef->script && !g_scr_data.anim.weapons[self->s.weapon].func )
	{
		Com_Error(ERR_DROP, "\x15" "cannot spawn turret '%s' which has a script, unless one instance placed in map", weaponinfoname);
	}

	turretInfo->fireTime = 0;
	turretInfo->stance = weapDef->stance;
	turretInfo->prevStance = TURRET_STANCE_INVALID;
	turretInfo->fireSndDelay = 0;

	if ( weapDef->loopFireSound && *weapDef->loopFireSound )
		turretInfo->fireSnd = G_SoundAliasIndexPermanent(weapDef->loopFireSound);
	else
		turretInfo->fireSnd = 0;

	if ( weapDef->loopFireSoundPlayer && *weapDef->loopFireSoundPlayer )
		turretInfo->fireSndPlayer = G_SoundAliasIndexPermanent(weapDef->loopFireSoundPlayer);
	else
		turretInfo->fireSndPlayer = 0;

	if ( weapDef->stopFireSound && *weapDef->stopFireSound )
		turretInfo->stopSnd = G_SoundAliasIndexPermanent(weapDef->stopFireSound);
	else
		turretInfo->stopSnd = 0;

	if ( weapDef->stopFireSoundPlayer && *weapDef->stopFireSoundPlayer )
		turretInfo->stopSndPlayer = G_SoundAliasIndexPermanent(weapDef->stopFireSoundPlayer);
	else
		turretInfo->stopSndPlayer = 0;

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("rightarc", "", &turretInfo->arcmin[1]) )
	{
		turretInfo->arcmin[1] = weapDef->rightArc;
	}

	turretInfo->arcmin[1] = turretInfo->arcmin[1] * -1.0f;

	if ( turretInfo->arcmin[1] > 0 )
	{
		turretInfo->arcmin[1] = 0;
	}

	turretInfo->initialYawmin = turretInfo->arcmin[1];

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("leftarc", "", &turretInfo->arcmax[1]) )
	{
		turretInfo->arcmax[1] = weapDef->leftArc;
	}

	if ( turretInfo->arcmax[1] < 0 )
	{
		turretInfo->arcmax[1] = 0;
	}

	turretInfo->initialYawmax = turretInfo->arcmax[1];

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("toparc", "", turretInfo->arcmin) )
	{
		turretInfo->arcmin[0] = weapDef->topArc;
	}

	turretInfo->arcmin[0] = turretInfo->arcmin[0] * -1.0f;

	if ( turretInfo->arcmin[0] > 0 )
	{
		turretInfo->arcmin[0] = 0;
	}

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("bottomarc", "", turretInfo->arcmax) )
	{
		turretInfo->arcmax[0] = weapDef->bottomArc;
	}

	if ( turretInfo->arcmax[0] < 0 )
	{
		turretInfo->arcmax[0] = 0;
	}

	if ( (!level.spawnVar.spawnVarsValid || !G_SpawnFloat("yawconvergencetime", "", &convergenceTime))
	        && (!level.spawnVar.spawnVarsValid || !G_SpawnFloat("convergencetime", "", &convergenceTime)) )
	{
		convergenceTime = weapDef->yawConvergenceTime;
	}

	if ( convergenceTime < 0 )
	{
		convergenceTime = 0;
	}

	turretInfo->convergenceTime[1] = (int)(convergenceTime * 1000.0f + 0.5f);

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("pitchconvergencetime", "", &convergenceTime) )
	{
		convergenceTime = weapDef->pitchConvergenceTime;
	}

	if ( convergenceTime < 0 )
	{
		convergenceTime = 0;
	}

	turretInfo->convergenceTime[0] = (int)(convergenceTime * 1000.0f + 0.5f);

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("suppressionTime", "", &suppressTime) )
	{
		suppressTime = weapDef->suppressionTime;
	}

	if ( suppressTime < 0 )
	{
		suppressTime = 0;
	}

	turretInfo->suppressTime = (int)(suppressTime * 1000.0f + 0.5f);

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("maxrange", "", &maxRange) )
	{
		maxRange = weapDef->maxRange;
	}

	turretInfo->maxRangeSquared = (maxRange > 0) ? (maxRange * maxRange) : FLT_MAX;

	turretInfo->dropPitch = -90;

	if ( !self->health )
	{
		self->health = 100;
	}

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("accuracy", "1", &turretInfo->accuracy) )
	{
		turretInfo->accuracy = weapDef->accuracy;
	}

	if ( turretInfo->accuracy < 0 )
	{
		turretInfo->accuracy = 0;
	}
	else if ( turretInfo->accuracy > 1 )
	{
		turretInfo->accuracy = 1;
	}

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("aiSpread", "1", &turretInfo->aiSpread) )
	{
		turretInfo->aiSpread = weapDef->aiSpread;
	}

	if ( turretInfo->aiSpread < 0 )
	{
		turretInfo->aiSpread = 0;
	}

	if ( !level.spawnVar.spawnVarsValid || !G_SpawnFloat("playerSpread", "1", &turretInfo->playerSpread) )
	{
		turretInfo->playerSpread = weapDef->playerSpread;
	}

	if ( turretInfo->playerSpread < 0 )
	{
		turretInfo->playerSpread = 0;
	}

	turretInfo->flags = 0x1003;
	turretInfo->state = 0;
	turretInfo->prevSentTarget = -1;
	turretInfo->eTeam = TEAM_NEUTRAL;

	self->clipmask = CONTENTS_SOLID;
	self->r.contents = CONTENTS_NONCOLLIDING | CONTENTS_DONOTENTER;
	self->r.svFlags = 0;
	self->s.eType = ET_MG42;
	self->flags |= FL_SUPPORTS_LINKTO;

	G_DObjUpdate(self);

	VectorSet(self->r.mins, -32, -32, 0);
	VectorSet(self->r.maxs, 32, 32, 56);

	G_SetOrigin(self, self->r.currentOrigin);
	G_SetAngle(self, self->r.currentAngles);

	VectorClear(self->s.angles2);

	self->handler = ENT_HANDLER_TURRET_INIT;
	self->nextthink = level.time + 50;

	self->s.apos.trType = TR_LINEAR_STOP;
	self->takedamage = qfalse;

	SV_LinkEntity(self);
}

/*QUAKED misc_mg42 (1 0 0) (-16 -16 -24) (16 16 24) HIGH NOTRIPOD
harc = horizonal fire arc Default is 57.5 (left and right)
varc = vertical fire arc Default is 45 (upwards and 22.5 down)
health = how much damage can it take default is 50
damage = determines how much the weapon will inflict if a non player uses it
"accuracy" all guns are 100% accurate an entry of 0.5 would make it 50%
*/
void SP_turret( gentity_t *self )
{
	const char *weaponinfoname;

	if ( !G_SpawnString("weaponinfo", "", &weaponinfoname) )
	{
		Com_Error( ERR_DROP, "\x15" "no weaponinfo specified for turret" );
	}

	G_SpawnTurret( self, weaponinfoname );
}
