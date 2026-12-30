#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"

qboolean G_BounceMissile( gentity_t *ent, trace_t *trace );
void G_ExplodeMissile( gentity_t *ent );
void G_MissileTrace( trace_t *results, const vec3_t start, const vec3_t end, int passEntityNum, int contentmask );
void G_MissileTrace_IgnoreEntity( trace_t *results, int hitId, gentity_t *ent, const vec3_t origin );
void G_RunMissile_Destabilize( gentity_t *ent );
void G_RunMissile_CreateWaterSplash( gentity_t *ent, trace_t *trace );
void G_RunMissile( gentity_t *ent );
gentity_t *fire_grenade( gentity_t *self, vec3_t start, vec3_t dir, int grenadeWPID, int iTime );
gentity_t *fire_rocket( gentity_t *self, vec3_t start, vec3_t dir );

/*
================
G_RunMissile_CreateWaterSplash
================
*/

void G_MissileLandAngles( gentity_t *ent, trace_t *trace, vec3_t vAngles, qboolean bForceAlign )
{
	int hitTime;
	float fSurfacePitch;
	float fAngleDelta;
	float fAbsAngDelta;
	vec3_t vLastAngles;
	float fMaxAlignAngle = 45.0f;
	float fMaxBounceAngle = 80.0f;

	hitTime = level.previousTime + (int)((level.time - level.previousTime) * trace->fraction);
	BG_EvaluateTrajectory(&ent->s.apos, hitTime, vAngles);
	VectorCopy(vAngles, vLastAngles);

	if ( trace->normal[2] > 0.1f )
	{
		fSurfacePitch = PitchForYawOnNormal(vAngles[1], trace->normal);
		fAngleDelta = AngleSubtract(fSurfacePitch, vAngles[0]);
		fAbsAngDelta = I_fabs(fAngleDelta);

		if ( !bForceAlign )
		{
			VectorCopy(vAngles, ent->s.apos.trBase);
			ent->s.apos.trTime = hitTime;

			if ( fAbsAngDelta < 80.0f )
			{
				ent->s.apos.trDelta[0] = ent->s.apos.trDelta[0] * (G_random() * 0.3f + 0.85f) * -1.0f;
			}
			else
			{
				ent->s.apos.trDelta[0] = ent->s.apos.trDelta[0] * (G_random() * 0.3f + 0.85f);
			}
		}

		vAngles[0] = AngleNormalize180(vAngles[0]);

		if ( bForceAlign || fAbsAngDelta < 45.0f )
		{
			if ( I_fabs(vAngles[0]) > 90.0f )
			{
				vAngles[0] = AngleNormalize360(fSurfacePitch + 180.0f);
			}
			else
			{
				vAngles[0] = AngleNormalize360(fSurfacePitch);
			}
		}
		else
		{
			if ( fAbsAngDelta < 80.0f )
			{
				vAngles[0] = AngleNormalize360(vAngles[0] + fAngleDelta * 0.25f);
			}
			else
			{
				vAngles[0] = AngleNormalize360(vAngles[0]);
			}
		}
	}
	else if ( !bForceAlign )
	{
		ent->s.apos.trDelta[0] = AngleNormalize360(ent->s.apos.trDelta[0] + (float)((G_rand() & 0x7F) - 63));
	}
}

/*
================
G_BounceMissile
================
*/
qboolean G_BounceMissile( gentity_t *ent, trace_t *trace )
{
	WeaponDef *weapDef;
	vec3_t velocity;
	vec3_t vDelta;
	vec3_t vAngles;
	float dot;
	float len;
	int hitTime;
	int contents;
	int surfType;

	weapDef = BG_GetWeaponDef(ent->s.weapon);
	contents = SV_PointContents(ent->r.currentOrigin, -1, CONTENTS_WATER);
	surfType = (unsigned char)((trace->surfaceFlags & 0x1F00000) >> 20);

	hitTime = level.previousTime + (int)((level.time - level.previousTime) * trace->fraction);
	BG_EvaluateTrajectoryDelta(&ent->s.pos, hitTime, velocity);
	dot = DotProduct(velocity, trace->normal);
	VectorMA(velocity, dot * -2.0f, trace->normal, ent->s.pos.trDelta);

	if ( trace->normal[2] > 0.7 )
	{
		ent->s.groundEntityNum = trace->entityNum;
	}

	if ( ent->s.eFlags & EF_BOUNCE )
	{
		len = Vec3Length(velocity);

		if ( len > 0 && dot <= 0 )
		{
			dot = dot / -len;
			len = (weapDef->perpendicularBounce[surfType] - weapDef->parallelBounce[surfType]) * dot + weapDef->parallelBounce[surfType];
			VectorScale(ent->s.pos.trDelta, len, ent->s.pos.trDelta);
		}

		if ( trace->normal[2] > 0.7 && Vec3Length(ent->s.pos.trDelta) < 20.0f )
		{
			G_SetOrigin(ent, ent->r.currentOrigin);
			G_MissileLandAngles(ent, trace, vAngles, qtrue);
			G_SetAngle(ent, vAngles);
			return qfalse;
		}
	}

	VectorScale(trace->normal, 0.1f, vDelta);

	if ( vDelta[2] > 0 )
	{
		vDelta[2] = 0;
	}

	VectorAdd(ent->r.currentOrigin, vDelta, ent->r.currentOrigin);
	VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;

	G_MissileLandAngles(ent, trace, vAngles, qfalse);
	VectorCopy(vAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;

	Actor_GrenadeBounced(ent, &level.gentities[trace->entityNum]);

	if ( contents )
	{
		return qfalse;
	}

	VectorSubtract(ent->s.pos.trDelta, velocity, velocity);
	dot = Vec3Length(velocity);

	if ( dot > 100.0f )
	{
		return qtrue;
	}

	return qfalse;
}

void G_MissileImpact( gentity_t *ent, trace_t *trace, vec3_t dir, vec3_t endpos )
{
	gentity_t *other;
	qboolean hitClient;
	vec3_t velocity;
	qboolean noMarks;
	WeaponDef *weapDef;
	int mod;
	int splashMod;

	hitClient = qfalse;

	other = &g_entities[trace->entityNum];
	weapDef = BG_GetWeaponDef(ent->s.weapon);
	mod = entityHandlers[ent->handler].methodOfDeath;

	if ( mod != MOD_GRENADE && ent->r.ownerNum != ENTITYNUM_NONE )
	{
		Actor_BroadcastLineEvent(&g_entities[ent->r.ownerNum], AI_EV_PROJECTILE_IMPACT, 0, g_entities[ent->r.ownerNum].s.pos.trBase, endpos, 0);
	}

	ent->s.surfType = (unsigned char)((trace->surfaceFlags & 0x1f00000) >> 20);

	// check for bounce
	if ( !other->takedamage && (ent->s.eFlags & EF_BOUNCE) )
	{
		if ( G_BounceMissile(ent, trace) && !trace->startsolid )
		{
			if ( !I_stricmp(weapDef->szInternalName, "potato") )
				G_AddEvent(ent, EV_POTATO_BOUNCE, (unsigned char)((trace->surfaceFlags & 0x1f00000) >> 20));
			else
				G_AddEvent(ent, EV_GRENADE_BOUNCE, (unsigned char)((trace->surfaceFlags & 0x1f00000) >> 20));
		}

		if ( !weapDef->projImpactExplode )
		{
			return;
		}
	}

	// impact damage
	if ( other->takedamage )
	{
		if ( ent->dmg )
		{
			if ( LogAccuracyHit(other, &g_entities[ent->r.ownerNum]) )
			{
				hitClient = qtrue;
			}

			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);

			if ( Vec3Length(velocity) == 0 )
			{
				velocity[2] = 1;    // stepped on a grenade
			}

			G_Damage(other, ent, ent->r.ownerNum != ENTITYNUM_NONE ? &g_entities[ent->r.ownerNum] : NULL,
			         velocity, ent->r.currentOrigin, ent->dmg, 0, mod, HITLOC_NONE);
		}

		if ( !weapDef->projImpactExplode )
		{
			if ( other->sentient && !trace->surfaceFlags )
			{
				trace->surfaceFlags = SURF_FLESH;
			}

			if ( G_BounceMissile(ent, trace) && !trace->startsolid )
			{
				if ( !I_stricmp(weapDef->szInternalName, "potato") )
					G_AddEvent(ent, EV_POTATO_BOUNCE, (unsigned char)((trace->surfaceFlags & 0x1f00000) >> 20));
				else
					G_AddEvent(ent, EV_GRENADE_BOUNCE, (unsigned char)((trace->surfaceFlags & 0x1f00000) >> 20));
			}
			return;
		}
	}

	// damage triggers
	if ( ent->dmg )
	{
		G_CheckHitTriggerDamage(ent->r.ownerNum != ENTITYNUM_NONE ? &g_entities[ent->r.ownerNum] : &g_entities[ENTITYNUM_WORLD],
		                        ent->r.currentOrigin, endpos, ent->dmg, mod);
	}

	noMarks = hitClient || trace->partName;

	if ( weapDef->projExplosionType == WEAPPROJEXP_GRENADE )
	{
		G_AddEvent(ent, EV_GRENADE_EXPLODE, DirToByte(trace->normal));
	}
	else if ( weapDef->projExplosionType == WEAPPROJEXP_ROCKET )
	{
		G_AddEvent(ent, noMarks ? EV_ROCKET_EXPLODE_NOMARKS : EV_ROCKET_EXPLODE, DirToByte(trace->normal));
	}
	else
	{
		G_AddEvent(ent, noMarks ? EV_CUSTOM_EXPLODE_NOMARKS : EV_CUSTOM_EXPLODE, DirToByte(trace->normal));
	}

	ent->s.surfType = (unsigned char)((trace->surfaceFlags & 0x1f00000) >> 20);
	ent->r.eventType |= 1;
	ent->s.eType = ET_GENERAL;
	ent->s.eFlags ^= EF_TELEPORT_BIT;
	ent->s.eFlags |= EF_NODRAW;
	ent->flags |= FL_NODRAW;

	G_SetOrigin(ent, endpos);

	// splash damage (doesn't apply to person directly hit)
	if ( weapDef->explosionInnerDamage )
	{
		splashMod = entityHandlers[ent->handler].splashMethodOfDeath;
		G_RadiusDamage(endpos, ent->parent, weapDef->explosionInnerDamage, weapDef->explosionOuterDamage, weapDef->explosionRadius, other, splashMod);
	}

	SV_LinkEntity(ent);
}

/*
================
G_ExplodeMissile

Explode a missile without an impact
================
*/
void G_ExplodeMissile( gentity_t *ent )
{
	vec3_t origin;
	vec3_t handPos;
	vec3_t end;
	trace_t trace;
	WeaponDef *weapDef;
	int splashMod;

	assert(ent);
	assert(ent->s.weapon);

	weapDef = BG_GetWeaponDef(ent->s.weapon);
	assert(weapDef);

	if ( weapDef->offhandClass == OFFHAND_CLASS_SMOKE_GRENADE && ent->s.groundEntityNum == ENTITYNUM_NONE )
	{
		ent->nextthink = 50;
		return;
	}

	// still in the hand of an actor
	if ( ent->activator && ent->activator->actor && (ent->r.svFlags & SVF_NOCLIENT) )
	{
		G_DObjGetWorldTagPos(ent->activator, scr_const.grenade_return_hand_tag, handPos);
		G_SetOrigin(ent, handPos);
		ent->r.svFlags &= ~SVF_NOCLIENT;
		G_EntDetach(ent->activator, weapDef->worldModel, scr_const.grenade_return_hand_tag);
	}
	else
	{
		BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
		G_SetOrigin(ent, origin);
	}

	Actor_DissociateGrenade(ent);

	ent->s.eType = ET_GENERAL;
	ent->s.eFlags |= EF_NODRAW;
	ent->flags |= FL_NODRAW;

	VectorCopy(ent->r.currentOrigin, end);

	//bani - #560
	end[2] -= 16;

	G_TraceCapsule(&trace, ent->r.currentOrigin, vec3_origin, vec3_origin, end, ent->s.number, MASK_SOLID);

	if ( weapDef->projExplosionType == WEAPPROJEXP_GRENADE )
	{
		G_AddEvent(ent, EV_GRENADE_EXPLODE, DirToByte(trace.normal));
	}
	else if ( weapDef->projExplosionType == WEAPPROJEXP_ROCKET )
	{
		G_AddEvent(ent, EV_ROCKET_EXPLODE, DirToByte(trace.normal));
	}
	else
	{
		G_AddEvent(ent, EV_CUSTOM_EXPLODE, DirToByte(trace.normal));
	}

	if ( SV_PointContents(ent->r.currentOrigin, -1, CONTENTS_WATER) )
		ent->s.surfType = SURF_TYPE_WATER;
	else
		ent->s.surfType = (unsigned char)( ( trace.surfaceFlags & 0x1f00000 ) >> 20 );

	ent->r.eventType |= 1;

	if ( weapDef->explosionInnerDamage )
	{
		splashMod = entityHandlers[ent->handler].splashMethodOfDeath;
		G_RadiusDamage(ent->r.currentOrigin, ent->parent, weapDef->explosionInnerDamage, weapDef->explosionOuterDamage, weapDef->explosionRadius, ent, splashMod);
	}

	SV_LinkEntity(ent);
}

/*
================
G_MissileTrace
================
*/
void G_MissileTrace( trace_t *results, const vec3_t start, const vec3_t end, int passEntityNum, int contentmask )
{
	vec3_t dir;

	G_LocationalTrace(results, start, end, passEntityNum, contentmask, bulletPriorityMap);

	if ( results->startsolid )
	{
		results->fraction = 0;

		VectorSubtract(start, end, dir);
		Vec3NormalizeTo(dir, results->normal);
	}
}

/*
================
G_MissileTrace_IgnoreEntity
================
*/
void G_MissileTrace_IgnoreEntity( trace_t *results, int hitId, gentity_t *ent, const vec3_t origin )
{
	gentity_t *hitEnt;
	int prevContents;

	hitEnt = &g_entities[hitId];
	prevContents = hitEnt->r.contents;
	hitEnt->r.contents = 0;

	G_MissileTrace(results, ent->r.currentOrigin, origin, ent->r.ownerNum, ent->clipmask);
	hitEnt->r.contents = prevContents;
}

/*
================
DrawMissileDebug
================
*/
void DrawMissileDebug( const vec3_t start, const vec3_t end )
{
	vec4_t color = { 1.0f, 0.0f, 0.0f, 1.0f };

	if ( g_debugBullets->current.integer >= 5 )
	{
		G_DebugLine(start, end, color, qtrue, 0);
	}
}

float G_RunMissile_GetPerturbation( float destabilizationCurvatureMax )
{
	return tan(destabilizationCurvatureMax * 0.017453292f);
}

/*
================
G_RunMissile_Destabilize
================
*/
void G_RunMissile_Destabilize( gentity_t *ent )
{
	vec3_t newAPos;
	vec3_t newAngleAccel;
	int i;
	float perturbationMax;
	float speed;
	WeaponDef *weapDef;

	if ( ent->s.pos.trTime + (int)ent->grenade.time < level.time )
	{
		weapDef = BG_GetWeaponDef(ent->s.weapon);

		VectorCopy(ent->s.pos.trDelta, newAPos);
		Vec3Normalize(newAPos);

		perturbationMax = G_RunMissile_GetPerturbation(weapDef->destabilizationAngleMax);

		for ( i = 0; i < 3; i++ )
		{
			newAngleAccel[i] = G_flrand(-1.0f, 1.0f);
		}

		VectorScale(newAngleAccel, perturbationMax, newAngleAccel);
		VectorAdd(newAPos, newAngleAccel, newAPos);

		Vec3Normalize(newAPos);

		speed = weapDef->projectileSpeed;

		for ( i = 0; i < 3; i++ )
		{
			ent->s.pos.trDelta[i] = (float)(newAPos[i] * (double)speed);
		}

		VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);

		vectoangles(newAPos, ent->r.currentAngles);
		G_SetAngle(ent, ent->r.currentAngles);

		ent->s.pos.trTime = level.time;

		if ( !(ent->flags & FL_MISSILE_DESTABILIZED) )
		{
			ent->grenade.time = weapDef->destabilizationBaseTime * 1000.0f;
		}
		else
		{
			ent->grenade.time *= weapDef->destabilizationTimeReductionRatio;
		}

		ent->flags |= FL_MISSILE_DESTABILIZED;
	}
}

/*
================
G_RunMissile_CreateWaterSplash
================
*/
void G_RunMissile_CreateWaterSplash( gentity_t *ent, trace_t *trace )
{
	vec3_t reflect;
	gentity_t *tent;

	assert(ent);
	assert(trace);

	Vec3NormalizeTo(ent->s.pos.trDelta, reflect);

	if ( reflect[2] < 0 )
	{
		reflect[2] *= -1.0f;
	}

	tent = G_TempEntity(ent->r.currentOrigin, EV_BULLET_HIT_LARGE);

	tent->s.eventParm = DirToByte(trace->normal);
	tent->s.eventParm2 = DirToByte(reflect);
	tent->s.surfType = (unsigned char)( ( trace->surfaceFlags & 0x1f00000 ) >> 20 );
	tent->s.otherEntityNum = ent->s.number;
}

/*
================
RunMissile_BroadcastActorEvents
================
*/
void RunMissile_BroadcastActorEvents( gentity_t *ent )
{
	if ( entityHandlers[ent->handler].methodOfDeath == MOD_GRENADE )
	{
		if ( level.time - ent->grenade.timestamp >= 500 )
		{
			Actor_BroadcastPointEvent(ent, AI_EV_GRENADE_PING, -1, ent->r.currentOrigin, 0);
			ent->grenade.timestamp = level.time;
		}
	}
	else
	{
		Actor_BroadcastPointEvent(ent, AI_EV_PROJECTILE_PING, -1, ent->r.currentOrigin, 0);
	}
}

/*
================
G_RunMissile
================
*/
void G_RunMissile( gentity_t *ent )
{
	vec3_t origin;
	vec3_t dir;
	trace_t tr;
	trace_t trDown;
	vec3_t vOldOrigin;
	int mod;
	vec3_t endpos;
	WeaponDef *weapDef;

	assert(ent);

	mod = entityHandlers[ent->handler].methodOfDeath;
	RunMissile_BroadcastActorEvents(ent);

	if ( ent->s.pos.trType == TR_STATIONARY && ent->s.groundEntityNum != ENTITYNUM_WORLD )
	{
		VectorCopy(ent->r.currentOrigin, origin);
		origin[2] -= 1.5f;
		G_MissileTrace(&tr, ent->r.currentOrigin, origin, ent->r.ownerNum, ent->clipmask);

		if ( tr.fraction == 1.0f )
		{
			ent->s.pos.trType = TR_GRAVITY;
			ent->s.pos.trTime = level.time;
			ent->s.pos.trDuration = 0;

			VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
			VectorClear(ent->s.pos.trDelta);
		}
	}

	VectorCopy(ent->r.currentOrigin, vOldOrigin);

	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
	VectorSubtract(origin, ent->r.currentOrigin, dir);

	if ( Vec3Normalize(dir) < 0.001f )
	{
		G_RunThink(ent);
		return;
	}

	// trace a line from the previous position to the current position,
	// ignoring interactions with the missile owner
	if ( I_fabs(ent->s.pos.trDelta[2]) > 30.0f && !SV_PointContents(ent->r.currentOrigin, -1, CONTENTS_WATER) )
	{
		G_MissileTrace(&tr, ent->r.currentOrigin, origin, ent->r.ownerNum, ent->clipmask | CONTENTS_WATER);
	}
	else
	{
		G_MissileTrace(&tr, ent->r.currentOrigin, origin, ent->r.ownerNum, ent->clipmask);
	}

	if ( ( tr.surfaceFlags & 0x1f00000 ) == ( SURF_TYPE_WATER << 20 ) )
	{
		G_RunMissile_CreateWaterSplash(ent, &tr);
		G_MissileTrace(&tr, ent->r.currentOrigin, origin, ent->r.ownerNum, ent->clipmask);
	}

	if ( mod == MOD_GRENADE && g_entities[tr.entityNum].flags & FL_NO_GRENADE_BOUNCE )
	{
		G_MissileTrace_IgnoreEntity(&tr, tr.entityNum, ent, origin);
	}

	Vec3Lerp(ent->r.currentOrigin, origin, tr.fraction, endpos);
	DrawMissileDebug(ent->r.currentOrigin, endpos);
	VectorCopy(endpos, ent->r.currentOrigin);

	if ( ent->s.eFlags & EF_BOUNCE )
	{
		if ( tr.fraction == 1.0f || tr.fraction < 1.0f && tr.normal[2] > (float)MIN_WALK_NORMAL )
		{
			VectorCopy(ent->r.currentOrigin, origin);
			origin[2] -= 1.5f;

			G_MissileTrace(&trDown, ent->r.currentOrigin, origin, ent->r.ownerNum, ent->clipmask);

			if ( trDown.fraction != 1.0f && trDown.entityNum == ENTITYNUM_WORLD )
			{
				tr = trDown;
				Vec3Lerp(ent->r.currentOrigin, origin, tr.fraction, endpos);

				ent->s.pos.trBase[2] = ent->s.pos.trBase[2] + ( endpos[2] + 1.5f - ent->r.currentOrigin[2] );

				VectorCopy(endpos, ent->r.currentOrigin);
				ent->r.currentOrigin[2] = ent->r.currentOrigin[2] + 1.5f;
			}
		}
	}

	SV_LinkEntity(ent);

	weapDef = BG_GetWeaponDef(ent->s.weapon);
	assert(weapDef);

	if ( mod == MOD_GRENADE )
	{
		G_GrenadeTouchTriggerDamage(ent, vOldOrigin, ent->r.currentOrigin, weapDef->explosionInnerDamage, mod);
	}

	if ( tr.fraction != 1.0f )
	{
		if ( tr.surfaceFlags & SURF_NOIMPACT )
		{
			G_FreeEntity(ent);
			return;
		}

		G_MissileImpact(ent, &tr, dir, endpos);

		if ( ent->s.eType != ET_MISSILE )
		{
			return;
		}
	}
	else
	{
		if ( Vec3Length(ent->s.pos.trDelta) != 0 )
		{
			ent->s.groundEntityNum = ENTITYNUM_NONE;

			if ( weapDef->weaponType == WEAPTYPE_PROJECTILE && !(ent->flags & FL_STABLE_MISSILES) )
			{
				G_RunMissile_Destabilize(ent);
			}
		}
	}

	G_RunThink(ent);
}

/*
================
PredictBounceMissile
================
*/
void PredictBounceMissile( gentity_t *ent, trajectory_t *pos, trace_t *trace, int hitTime, vec3_t endpos )
{
	WeaponDef *weapDef;
	vec3_t velocity;
	vec3_t origin;
	vec3_t vDelta;
	float dot;
	float len;
	int surfType;

	weapDef = BG_GetWeaponDef(ent->s.weapon);
	surfType = (unsigned char)((trace->surfaceFlags & 0x1F00000) >> 20);

	BG_EvaluateTrajectory(pos, hitTime, origin);
	BG_EvaluateTrajectoryDelta(pos, hitTime, velocity);
	dot = DotProduct(velocity, trace->normal);
	VectorMA(velocity, dot * -2.0f, trace->normal, pos->trDelta);

	if ( ent->s.eFlags & EF_BOUNCE )
	{
		len = Vec3Length(velocity);

		if ( len > 0 && dot <= 0 )
		{
			dot = dot / -len;
			len = (weapDef->perpendicularBounce[surfType] - weapDef->parallelBounce[surfType]) * dot + weapDef->parallelBounce[surfType];
			VectorScale(pos->trDelta, len, pos->trDelta);
		}

		if ( trace->normal[2] > 0.7f && Vec3Length(pos->trDelta) < 20.0f )
		{
			VectorCopy(endpos, pos->trBase);
			pos->trType = TR_STATIONARY;
			pos->trTime = 0;
			pos->trDuration = 0;
			VectorClear(pos->trDelta);
			return;
		}
	}

	VectorScale(trace->normal, 0.1f, vDelta);

	if ( vDelta[2] > 0 )
	{
		vDelta[2] = 0;
	}

	VectorAdd(origin, vDelta, pos->trBase);
	pos->trTime = hitTime;
}

/*
================
G_PredictMissile
================
*/
int G_PredictMissile( gentity_t *ent, int duration, vec3_t vLandPos, qboolean allowBounce, int *timeAtRest )
{
	gentity_t backupEnt;
	trajectory_t pos;
	vec3_t org;
	vec3_t origin;
	vec3_t endpos;
	trace_t tr;
	int time;

	pos = ent->s.pos;
	BG_EvaluateTrajectory(&pos, level.time, org);
	backupEnt = *ent;
	*timeAtRest = ent->nextthink;

	for ( time = level.time + 50; time < level.time + duration; time += 50 )
	{
		BG_EvaluateTrajectory(&pos, time, origin);
		G_MissileTrace(&tr, org, origin, ent->r.ownerNum, ent->clipmask);

		if ( tr.startsolid )
		{
			*ent = backupEnt;
			return 0;
		}

		Vec3Lerp(org, origin, tr.fraction, endpos);
		VectorCopy(endpos, org);

		if ( tr.fraction == 1.0f || tr.fraction < 1.0f && tr.normal[2] > (float)MIN_WALK_NORMAL )
		{
			VectorCopy(endpos, origin);
			origin[2] -= 1.5f;

			G_MissileTrace(&tr, org, origin, ent->r.ownerNum, ent->clipmask);
			Vec3Lerp(endpos, origin, tr.fraction, endpos);

			if ( tr.fraction == 1.0f )
			{
				continue;
			}

			pos.trBase[2] = pos.trBase[2] + ( endpos[2] + 1.5f - org[2] );

			VectorCopy(endpos, org);
			org[2] += 1.5f;
		}

		if ( tr.surfaceFlags & SURF_NOIMPACT )
		{
			*ent = backupEnt;
			return 0;
		}

		if ( allowBounce && (ent->s.eFlags & EF_BOUNCE) )
		{
			PredictBounceMissile(ent, &pos, &tr, time - (int)(tr.fraction * -50.0f) - 50, endpos);
			pos.trTime = time;

			if ( pos.trType != TR_STATIONARY )
			{
				continue;
			}
		}

		*timeAtRest = time;
		break;
	}

	VectorCopy(org, vLandPos);
	*ent = backupEnt;

	if ( allowBounce && (ent->s.eFlags & EF_BOUNCE) )
	{
		return ent->nextthink;
	}

	return time;
}

/*
=================
fire_grenade

	NOTE!!!! NOTE!!!!!

	This accepts a /non-normalized/ direction vector to allow specification
	of how hard it's thrown.  Please scale the vector before calling.

=================
*/
gentity_t *fire_grenade( gentity_t *self, vec3_t start, vec3_t dir, int grenadeWPID, int iTime )
{
	gentity_t *bolt;
	WeaponDef *weapDef;

	bolt = G_Spawn();

	// no self->client for shooter_grenade's
	if ( self->client && self->client->ps.grenadeTimeLeft )
	{
		bolt->nextthink = level.time + self->client->ps.grenadeTimeLeft;
		self->client->ps.grenadeTimeLeft = 0;
	}
	else
	{
		bolt->nextthink = level.time + iTime;
	}

	bolt->handler = ENT_HANDLER_GRENADE;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = grenadeWPID;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;

	weapDef = BG_GetWeaponDef(grenadeWPID);
	Scr_SetString(&bolt->classname, scr_const.grenade);

	bolt->dmg = weapDef->damage;
	bolt->s.eFlags = EF_BOUNCE;
	bolt->clipmask = MASK_MISSILESHOT & ~CONTENTS_WATER;

	bolt->s.time = level.time + MISSILE_PRESTEP_TIME;     // move a bit on the very first frame
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;

	VectorCopy(start, bolt->s.pos.trBase);
	VectorCopy(dir, bolt->s.pos.trDelta);

	bolt->s.apos.trType = TR_LINEAR;
	bolt->s.apos.trTime = level.time;
	vectoangles(dir, bolt->s.apos.trBase);

	bolt->s.apos.trBase[0] = AngleNormalize360(bolt->s.apos.trBase[0] - 120);

	bolt->s.apos.trDelta[0] = G_flrand(-45, 45) + 720;
	bolt->s.apos.trDelta[1] = 0;
	bolt->s.apos.trDelta[2] = G_flrand(-45, 45) + 360;

	VectorCopy(start, bolt->r.currentOrigin);
	VectorCopy(bolt->s.apos.trBase, bolt->r.currentAngles);

	G_SetModel(bolt, weapDef->projectileModel);
	G_DObjUpdate(bolt);

	return bolt;
}

/*
=================
fire_rocket
=================
*/
gentity_t *fire_rocket( gentity_t *self, vec3_t start, vec3_t dir )
{
	gentity_t *bolt;
	WeaponDef *weapDef;

	Vec3Normalize( dir );
	weapDef = BG_GetWeaponDef( self->s.weapon );

	bolt = G_Spawn();
	Scr_SetString(&bolt->classname, scr_const.rocket);
	bolt->nextthink = level.time + 30000;    // push it out a little
	bolt->handler = ENT_HANDLER_ROCKET;
	bolt->s.eType = ET_MISSILE;
	bolt->s.eFlags |= EF_PROJECTILE;

	//DHM - Nerve :: Use the correct weapon in multiplayer
	bolt->s.weapon = self->s.weapon;

	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->dmg = weapDef->damage; // JPW NERVE
	bolt->clipmask = MASK_MISSILESHOT & ~CONTENTS_WATER;

	bolt->s.time = level.time + MISSILE_PRESTEP_TIME;
	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;      // move a bit on the very first frame

	VectorCopy(start, bolt->s.pos.trBase);
	VectorScale(dir, weapDef->projectileSpeed, bolt->s.pos.trDelta);
	VectorCopy(start, bolt->r.currentOrigin);

	vectoangles(dir, bolt->r.currentAngles);
	G_SetAngle(bolt, bolt->r.currentAngles);
	G_SetModel(bolt, weapDef->projectileModel);

	bolt->grenade.time = (float)weapDef->destabilizeDistance / (float)weapDef->projectileSpeed * 1000.0f;
	bolt->flags |= self->flags & FL_STABLE_MISSILES;
	G_DObjUpdate(bolt);

	return bolt;
}


