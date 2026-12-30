#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../server/server.h"

#define MASK_USE_AREA 0x204000
#define MASK_LOOKAT_FIRST 0x2280e801
#define MASK_LOOKAT_SECOND 0x280e801
#define CONTENTS_USE_TRIGGER 0x200000
#define CONTENTS_LOOKAT_SENTIENT 0x4000
#define SURF_LOOKAT_IGNORE 0x10
#define PMF_LOOKAT_NOAVOID 0x8000000
#define BUTTON_USE 0x20
#define BUTTON_USE_RELOAD 0x28

static void Player_UseEntity( gentity_t *playerEnt, gentity_t *useEnt )
{
	fn_use use;
	fn_touch touch;

	use = entityHandlers[useEnt->handler].use;
	touch = entityHandlers[useEnt->handler].touch;

	if ( useEnt->s.eType == ET_ITEM )
	{
		Scr_AddEntity(playerEnt);
		Scr_Notify(useEnt, scr_const.touch, 1);
		useEnt->active = 1;
		if ( touch )
		{
			touch(useEnt, playerEnt, 0);
		}
	}
	else
	{
		if ( useEnt->s.eType == ET_ACTOR )
		{
			Sentient_StealClaimNode(playerEnt->sentient, useEnt->sentient);
		}
		Scr_AddEntity(playerEnt);
		Scr_Notify(useEnt, scr_const.trigger, 1);
		if ( use )
		{
			use(useEnt, playerEnt, playerEnt);
		}
	}

	playerEnt->client->useHoldEntity = ENTITYNUM_NONE;
}

static bool Player_ActivateCmd( gentity_t *ent )
{
	gentity_t *vehEnt;

	if ( !Scr_IsSystemActive(1) )
	{
		return false;
	}

	ent->client->useHoldEntity = ENTITYNUM_NONE;
	vehEnt = G_IsVehicleUnusable(ent);
	if ( vehEnt )
	{
		Player_UseEntity(ent, vehEnt);
		return true;
	}

	if ( ent->active )
	{
		if ( ent->client->ps.eFlags & (EF_TURRET_PRONE | EF_TURRET_DUCK) )
		{
			ent->active = 2;
		}
		else
		{
			ent->active = 0;
		}
		return true;
	}

	if ( ent->client->ps.pm_flags & PMF_MANTLE )
	{
		return true;
	}

	if ( ent->client->ps.cursorHintEntIndex == ENTITYNUM_NONE )
	{
		return false;
	}

	ent->client->useHoldEntity = ent->client->ps.cursorHintEntIndex;
	ent->client->useHoldTime = level.time;
	return true;
}

static void Player_ActivateHoldCmd( gentity_t *ent )
{
	gentity_t *useEnt;

	if ( !Scr_IsSystemActive(1) )
	{
		return;
	}

	if ( ent->client->useHoldEntity == ENTITYNUM_NONE )
	{
		return;
	}

	if ( level.time - ent->client->useHoldTime < g_useholdtime->current.integer )
	{
		return;
	}

	useEnt = &g_entities[ent->client->useHoldEntity];
	if ( !useEnt->r.inuse )
	{
		useEnt->client->useHoldEntity = ENTITYNUM_NONE;
		return;
	}

	Player_UseEntity(ent, useEnt);
}

void Player_UpdateActivate( gentity_t *ent )
{
	bool useSucceeded;

	ent->client->ps.pm_flags &= ~PMF_RELOAD;

	if ( ent->client->ps.weaponstate >= WEAPON_BINOCULARS_INIT && ent->client->ps.weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	useSucceeded = false;

	if ( ent->client->useHoldEntity != ENTITYNUM_NONE && (ent->client->oldbuttons & BUTTON_USE) && !(ent->client->buttons & BUTTON_USE) )
	{
		ent->client->ps.pm_flags |= PMF_RELOAD;
		return;
	}

	if ( ent->client->latched_buttons & BUTTON_USE_RELOAD )
	{
		useSucceeded = Player_ActivateCmd(ent);
	}

	if ( ent->client->useHoldEntity != ENTITYNUM_NONE || useSucceeded )
	{
		if ( ent->client->buttons & BUTTON_USE_RELOAD )
		{
			Player_ActivateHoldCmd(ent);
		}
	}
	else if ( ent->client->latched_buttons & BUTTON_USE )
	{
		ent->client->ps.pm_flags |= PMF_RELOAD;
	}
}

static int compare_use( const void *pe1, const void *pe2 )
{
	return (int)(((const useList_t *)pe1)->score - ((const useList_t *)pe2)->score);
}

static int Player_GetUseList( gentity_t *ent, useList_t *useList )
{
	playerState_t *ps;
	gentity_t *hit;
	vec3_t forward;
	vec3_t mins;
	vec3_t maxs;
	vec3_t origin;
	vec3_t usePos;
	vec3_t useDir;
	float dist;
	float frac;
	int touch[MAX_GENTITIES];
	int num;
	int useCount;
	int i;
	int otherEntCount;
	vec3_t playerMin;
	vec3_t playerMax;
	float maxDist;
	int itemEntCount;
	float dot;

	static const vec3_t range = { 108.0f, 108.0f, 96.0f };
	itemEntCount = 0;

	ps = &ent->client->ps;

	G_GetPlayerViewOrigin(ent, origin);
	G_GetPlayerViewDirection(ent, forward, NULL, NULL);

	VectorAdd(ps->origin, ps->mins, playerMin);
	VectorAdd(ps->origin, ps->maxs, playerMax);

	VectorSubtract(origin, range, mins);
	VectorAdd(origin, range, maxs);

	num = CM_AreaEntities(mins, maxs, touch, MAX_GENTITIES, MASK_USE_AREA);
	useCount = 0;

	for ( i = 0; i < num; i++ )
	{
		hit = &g_entities[touch[i]];

		if ( ent == hit )
		{
			continue;
		}

		if ( hit->s.eType != ET_ITEM && !(hit->r.contents & CONTENTS_USE_TRIGGER) && !(hit->actor && hit->actor->useable) )
		{
			continue;
		}

		if ( hit->classname == scr_const.trigger_use_touch )
		{
			if ( hit->r.absmin[0] > playerMax[0] )
			{
				continue;
			}

			if ( hit->r.absmax[0] < playerMin[0] )
			{
				continue;
			}

			if ( hit->r.absmin[1] > playerMax[1] )
			{
				continue;
			}

			if ( hit->r.absmax[1] < playerMin[1] )
			{
				continue;
			}

			if ( hit->r.absmin[2] > playerMax[2] )
			{
				continue;
			}

			if ( hit->r.absmax[2] < playerMin[2] )
			{
				continue;
			}

			if ( !SV_EntityContact(playerMin, playerMax, hit) )
			{
				continue;
			}

			useList[useCount].score = -144.0f;
			useList[useCount].ent = hit;
			useCount++;
		}
		else
		{
			maxDist = (hit->s.eType == ET_VEHICLE) ? 128.0f : 72.0f;

			VectorAdd(hit->r.absmin, hit->r.absmax, usePos);
			VectorScale(usePos, 0.5f, usePos);
			VectorSubtract(usePos, origin, useDir);

			dist = Vec3Normalize(useDir);

			if ( dist > maxDist )
			{
				continue;
			}

			dot = DotProduct(useDir, forward);
			frac = 1.0f - (dot + 1.0f) * 0.5f;
			useList[useCount].score = frac * 144.0f;

			if ( hit->classname == scr_const.trigger_use )
			{
				useList[useCount].score -= 144.0f;
			}

			if ( hit->s.eType == ET_ITEM && !BG_CanItemBeGrabbed(&hit->s, &ent->client->ps, qfalse) )
			{
				useList[useCount].score += 10000.0f;
				itemEntCount++;
			}

			useList[useCount].ent = hit;
			useList[useCount].score += dist;
			useCount++;
		}
	}

	qsort(useList, useCount, sizeof(useList_t), compare_use);
	useCount -= itemEntCount;
	otherEntCount = 0;

	for ( i = 0; i < useCount; i++ )
	{
		ent = useList[i].ent;

		if ( ent->classname == scr_const.trigger_use_touch )
		{
			continue;
		}

		const float *hi = ent->r.absmax;
		VectorAdd(ent->r.absmin, hi, usePos);
		VectorScale(usePos, 0.5f, usePos);

		if ( ent->s.eType == ET_MG42 )
		{
			G_DObjGetWorldTagPos(ent, scr_const.tag_aim, usePos);
		}

		if ( !G_TraceCapsuleComplete(origin, vec3_origin, vec3_origin, usePos, ps->clientNum, CONTENTS_SOLID | CONTENTS_GLASS) )
		{
			useList[i].score += 10000.0f;
			otherEntCount++;
		}
	}

	qsort(useList, useCount, sizeof(useList_t), compare_use);
	return useCount - otherEntCount;
}

static void G_UpdateFriendlyOverlay( gentity_t *ent )
{
	gentity_t *lookatEnt;

	lookatEnt = ent->client->pLookatEnt;
	if ( !lookatEnt )
	{
		SV_SetConfigstring(11, va("%s", "none"));
		return;
	}

	if ( lookatEnt->actor && lookatEnt->actor->properName )
	{
		int weapIndex;
		WeaponDef *weapDef;

		SV_SetConfigstring(11, va("\x15%s", SL_ConvertToString(lookatEnt->actor->properName)));
		weapIndex = G_GetWeaponIndexForName(SL_ConvertToString(lookatEnt->actor->weaponName));
		weapDef = BG_GetWeaponDef(weapIndex);
		SV_SetConfigstring(12, va("%s", weapDef->szOverlayName));
		return;
	}

	if ( lookatEnt->s.eType == ET_VEHICLE )
	{
		if ( lookatEnt->scr_vehicle->lookAtText0 )
		{
			SV_SetConfigstring(11, va("\x15%s", SL_ConvertToString(lookatEnt->scr_vehicle->lookAtText0)));
			if ( lookatEnt->scr_vehicle->lookAtText1 )
			{
				SV_SetConfigstring(12, SL_ConvertToString(lookatEnt->scr_vehicle->lookAtText1));
			}
			else
			{
				SV_SetConfigstring(12, "none");
			}
		}
		else
		{
			SV_SetConfigstring(11, "none");
		}
		return;
	}

	if ( lookatEnt->lookAtText0 )
	{
		SV_SetConfigstring(11, va("\x15%s", SL_ConvertToString(lookatEnt->lookAtText0)));
		if ( lookatEnt->lookAtText1 )
		{
			SV_SetConfigstring(12, SL_ConvertToString(lookatEnt->lookAtText1));
		}
		else
		{
			SV_SetConfigstring(12, "none");
		}
		return;
	}

	SV_SetConfigstring(11, va("%s", "none"));
}

int Player_GetItemCursorHint( const gclient_t *client, const gentity_t *traceEnt )
{
	const gitem_t *item;
	int hint;
	WeaponDef *weapDef;

	item = &bg_itemlist[traceEnt->item.index];
	hint = 0;

	switch ( item->giType )
	{
	case IT_WEAPON:
		weapDef = BG_GetWeaponDef(item->giTag);

		if ( weapDef->weapType == WEAPTYPE_GRENADE )
			break;

		if ( !Com_BitCheck(client->ps.weapons, item->giTag) )
			hint = item->giTag + 4;
		break;

	case IT_HEALTH:
		hint = 3;
		break;
	}

	return hint;
}

static void Player_SetTurretDropHint( gentity_t *ent )
{
	playerState_t *ps;
	gentity_t *turret;

	ps = &ent->client->ps;
	turret = &level.gentities[ps->viewlocked_entNum];
	if ( BG_GetWeaponDef(turret->s.weapon)->dropHintString[0] )
	{
		ps->cursorHintEntIndex = ENTITYNUM_NONE;
		ps->cursorHint = turret->s.weapon + 4;
		ps->cursorHintString = BG_GetWeaponDef(turret->s.weapon)->dropHintStringIndex;
	}
}

void Player_UpdateCursorHints( gentity_t *ent )
{
	useList_t useList[MAX_GENTITIES];
	playerState_t *ps;
	gentity_t *traceEnt;
	int hintType;
	int itemHintType;
	int hintString;
	int numUsable;
	int i;

	ps = &ent->client->ps;
	ps->cursorHint = 0;
	ps->cursorHintString = -1;
	ps->cursorHintEntIndex = ENTITYNUM_NONE;

	if ( g_reloading->current.integer )
	{
		return;
	}

	if ( ent->health <= 0 )
	{
		return;
	}

	G_UpdateFriendlyOverlay(ent);

	if ( ent->client->ps.weaponstate >= WEAPON_BINOCULARS_INIT && ent->client->ps.weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	if ( G_IsVehicleUnusable(ent) )
	{
		return;
	}

	if ( ent->active )
	{
		if ( ps->eFlags & (EF_TURRET_PRONE | EF_TURRET_DUCK) )
		{
			Player_SetTurretDropHint(ent);
		}
		return;
	}

	if ( ent->client->ps.pm_flags & PMF_MANTLE )
	{
		return;
	}

	numUsable = Player_GetUseList(ent, useList);
	if ( !numUsable )
	{
		return;
	}

	hintType = 0;
	hintString = -1;

	for ( i = 0; i < numUsable; i++ )
	{
		traceEnt = useList[i].ent;
		switch ( traceEnt->s.eType )
		{
		case ET_ACTOR:
			if ( traceEnt->sentient && (traceEnt->sentient->eTeam == TEAM_ALLIES || traceEnt->sentient->eTeam == TEAM_NEUTRAL) )
			{
				hintType = 4;
			}
			if ( traceEnt->actor->iUseHintString >= 0 )
			{
				hintString = traceEnt->actor->iUseHintString;
			}
			break;

		case ET_GENERAL:
			if ( traceEnt->classname == scr_const.trigger_use || traceEnt->classname == scr_const.trigger_use_touch )
			{
				hintType = traceEnt->s.dmgFlags;
				if ( hintType && traceEnt->s.scale != 0xff )
				{
					hintString = traceEnt->s.scale;
				}
			}
			break;

		case ET_MG42:
			if ( !G_IsTurretUsable(traceEnt, ent) )
			{
				continue;
			}
			hintType = traceEnt->s.weapon + 4;
			if ( *BG_GetWeaponDef(traceEnt->s.weapon)->szUseHintString )
			{
				hintString = BG_GetWeaponDef(traceEnt->s.weapon)->iUseHintStringIndex;
			}
			break;

		case ET_ITEM:
			itemHintType = Player_GetItemCursorHint(ent->client, traceEnt);
			if ( !itemHintType )
			{
				continue;
			}
			hintType = itemHintType;
			break;

		case ET_VEHICLE:
			if ( !G_IsVehicleUsable(traceEnt, ent) )
			{
				continue;
			}
			hintType = 2;
			if ( *BG_GetWeaponDef(traceEnt->s.weapon)->szUseHintString )
			{
				hintString = BG_GetWeaponDef(traceEnt->s.weapon)->iUseHintStringIndex;
			}
			break;

		default:
			continue;
		}

		ps->cursorHintEntIndex = traceEnt->s.number;
		ps->cursorHint = hintType;
		ps->cursorHintString = hintString;
		if ( !ps->cursorHint )
		{
			ps->cursorHintEntIndex = ENTITYNUM_NONE;
		}
		return;
	}
}

static gentity_t *Player_UpdateLookAtEntityTrace( trace_t *trace, const float *start, const float *end, int passEntityNum, int contentmask, unsigned char *priorityMap, const float *forward )
{
	vec3_t contactEnd;
	float vis;

	G_LocationalTrace(trace, start, end, passEntityNum, contentmask, priorityMap);
	if ( trace->entityNum >= ENTITYNUM_WORLD )
	{
		return NULL;
	}

	VectorMA(start, trace->fraction * 15000.0f, forward, contactEnd);
	vis = SV_FX_GetVisibility(start, contactEnd);
	if ( vis < 0.0001f )
	{
		return NULL;
	}

	return &g_entities[trace->entityNum];
}

void Player_UpdateLookAtEntity( gentity_t *ent )
{
	WeaponDef *weapDef;
	playerState_t *ps;
	gentity_t *traceEnt;
	trace_t trace;
	vec3_t start;
	vec3_t end;
	vec3_t forward;
	unsigned char *pPriorityMap;
	vec3_t delta;
	float distSq;

	ps = &ent->client->ps;
	ps->pm_flags &= ~(PMF_LOOKAT_FRIEND | PMF_LOOKAT_ENEMY | PMF_LOOKAT_NOAVOID);
	ent->client->pLookatEnt = NULL;

	G_GetPlayerViewOrigin(ent, start);
	G_GetPlayerViewDirection(ent, forward, NULL, NULL);

	if ( ps->eFlags & (EF_TURRET_PRONE | EF_TURRET_DUCK | EF_VEHICLE_ACTIVE) )
	{
		weapDef = BG_GetWeaponDef(g_entities[ps->viewlocked_entNum].s.weapon);
	}
	else
	{
		weapDef = BG_GetWeaponDef(ent->client->ps.weapon);
	}

	if ( ent->client->ps.weapon && weapDef->bRifleBullet )
	{
		pPriorityMap = riflePriorityMap;
	}
	else
	{
		pPriorityMap = bulletPriorityMap;
	}

	VectorMA(start, 15000.0f, forward, end);
	traceEnt = Player_UpdateLookAtEntityTrace(&trace, start, end, ent->s.number, MASK_LOOKAT_FIRST, pPriorityMap, forward);
	if ( !traceEnt )
	{
		return;
	}

	if ( traceEnt->classname == scr_const.trigger_lookat )
	{
		ent->client->pLookatEnt = traceEnt;
		G_Trigger(traceEnt, ent);
		traceEnt = Player_UpdateLookAtEntityTrace(&trace, start, end, ent->s.number, MASK_LOOKAT_SECOND, pPriorityMap, forward);
		if ( !traceEnt )
		{
			return;
		}
	}

	if ( traceEnt->r.contents & CONTENTS_LOOKAT_SENTIENT )
	{
		if ( trace.surfaceFlags & SURF_LOOKAT_IGNORE )
		{
			return;
		}

		VectorSubtract(traceEnt->r.currentOrigin, start, delta);

		if ( (1 << traceEnt->sentient->eTeam) & ~(1 << Sentient_EnemyTeam(ent->sentient->eTeam)) )
		{
			distSq = Vec3LengthSq(delta);
			if ( distSq < g_friendlyNameDist->current.value * g_friendlyNameDist->current.value && !ent->client->pLookatEnt )
			{
				ent->client->pLookatEnt = traceEnt;
			}
			if ( distSq < g_friendlyfireDist->current.value * g_friendlyfireDist->current.value )
			{
				ps->pm_flags |= PMF_LOOKAT_FRIEND;
				if ( traceEnt->actor && (traceEnt->actor->bDontAvoidPlayer || !(traceEnt->actor->Physics.iTraceMask & 0x2000000)) )
				{
					ps->pm_flags |= PMF_LOOKAT_NOAVOID;
				}
			}
		}
		else if ( Vec3LengthSq(delta) < weapDef->enemyCrosshairRange * weapDef->enemyCrosshairRange )
		{
			if ( !ent->client->pLookatEnt )
			{
				ent->client->pLookatEnt = traceEnt;
			}
			ps->pm_flags |= PMF_LOOKAT_ENEMY;
		}
	}
	else if ( traceEnt->s.eType == ET_VEHICLE && !ent->client->pLookatEnt )
	{
		VectorSubtract(traceEnt->r.currentOrigin, start, delta);
		distSq = Vec3LengthSq(delta);
		if ( distSq < g_friendlyNameDist->current.value * g_friendlyNameDist->current.value )
		{
			ent->client->pLookatEnt = traceEnt;
		}
		if ( distSq < weapDef->enemyCrosshairRange * weapDef->enemyCrosshairRange && (ps->eFlags & EF_VEHICLE_ACTIVE) )
		{
			if ( (1 << traceEnt->scr_vehicle->team) & (1 << Sentient_EnemyTeam(ent->sentient->eTeam)) )
			{
				ps->pm_flags |= PMF_LOOKAT_ENEMY;
			}
			else
			{
				ps->pm_flags |= PMF_LOOKAT_FRIEND;
			}
		}
	}
	else if ( traceEnt->lookAtText0 && !ent->client->pLookatEnt )
	{
		float distance;

		VectorSubtract(traceEnt->r.currentOrigin, start, delta);
		distance = Vec3LengthSq(delta);
		if ( distance < g_friendlyNameDist->current.value * g_friendlyNameDist->current.value )
		{
			ent->client->pLookatEnt = traceEnt;
		}
		if ( traceEnt->s.eType == ET_SCRIPTMOVER && distance < g_friendlyfireDist->current.value * g_friendlyfireDist->current.value )
		{
			ps->pm_flags |= PMF_LOOKAT_FRIEND;
		}
	}
}

void Player_CheckFriendlyFireUse( playerState_t *ps )
{
	gentity_t *ent;
	vec3_t delta;

	if ( ps->clientNum < 0 || ps->clientNum >= 1 )
	{
		return;
	}

	ent = &g_entities[ps->clientNum];
	if ( !ent->client->pLookatEnt || !ent->client->pLookatEnt->actor || ent->client->pLookatEnt->health <= 0 )
	{
		return;
	}

	if ( ent->client->iLastFriendlyUseTime > level.time )
	{
		return;
	}

	VectorSubtract(ent->client->pLookatEnt->r.currentOrigin, ent->r.currentOrigin, delta);
	if ( Vec3Length(delta) > g_friendlyfireUseDist->current.value )
	{
		return;
	}

	ent->client->iLastFriendlyUseTime = level.time + g_friendlyfireUseTime->current.integer;
	Sentient_StealClaimNode(ent->sentient, ent->client->pLookatEnt->sentient);
	Scr_AddEntity(ent);
	Scr_Notify(ent->client->pLookatEnt, scr_const.trigger, 1);
}
