#include "../qcommon/qcommon.h"
#include "g_shared_mp.h"

void Player_UseEntity( gentity_t *playerEnt, gentity_t *useEnt )
{
	void (*use)(gentity_t *, gentity_t *, gentity_t *);
	void (*touch)(gentity_t *, gentity_t *, int);

	use = entityHandlers[useEnt->handler].use;
	touch = entityHandlers[useEnt->handler].touch;

	if ( useEnt->s.eType == ET_ITEM )
	{
		Scr_AddEntity(playerEnt);
		Scr_Notify(useEnt, scr_const.touch, 1);

		useEnt->active = qtrue;

		if ( touch )
		{
			touch(useEnt, playerEnt, 0);
		}
	}
	else if ( useEnt->s.eType != ET_TURRET || G_IsTurretUsable(useEnt, playerEnt) )
	{
		Scr_AddEntity(playerEnt);
		Scr_Notify(useEnt, scr_const.trigger, 1);

		if ( use )
		{
			use(useEnt, playerEnt, playerEnt);
		}
	}

	playerEnt->client->useHoldEntity = ENTITYNUM_NONE;
}

bool Player_ActivateCmd( gentity_t *ent )
{
	if ( !Scr_IsSystemActive() )
	{
		return false;
	}

	ent->client->useHoldEntity = ENTITYNUM_NONE;

	if ( ent->active )
	{
		if ( ent->client->ps.eFlags & EF_TURRET_ACTIVE )
			ent->active = ACTIVE_TURRET;
		else
			ent->active = qfalse;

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

void Player_ActivateHoldCmd( gentity_t *ent )
{
	gentity_t *useEnt;

	if ( !Scr_IsSystemActive() )
	{
		return;
	}

	if ( ent->client->useHoldEntity == ENTITYNUM_NONE )
	{
		return;
	}

	if ( level.time - ent->client->lastSpawnTime < g_useholdspawndelay->current.integer )
	{
		return;
	}

	if ( level.time - ent->client->useHoldTime < g_useholdtime->current.integer )
	{
		return;
	}

	useEnt = &g_entities[ent->client->useHoldEntity];
	Player_UseEntity(ent, useEnt);
}

void Player_UpdateActivate( gentity_t *ent )
{
	bool useSucceeded;

	ent->client->ps.pm_flags &= ~PMF_RELOAD;

	// using binoculars
	if ( ent->client->ps.weaponstate >= WEAPON_BINOCULARS_INIT && ent->client->ps.weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	useSucceeded = false;

	if ( ent->client->useHoldEntity != ENTITYNUM_NONE && ent->client->oldbuttons & BUTTON_USERELOAD && !(ent->client->buttons & BUTTON_USERELOAD) )
	{
		ent->client->ps.pm_flags |= PMF_RELOAD;
		return;
	}

	if ( ent->client->latched_buttons & ( BUTTON_USE | BUTTON_USERELOAD ) )
	{
		useSucceeded = Player_ActivateCmd(ent);
	}

	if ( ent->client->useHoldEntity == ENTITYNUM_NONE && !useSucceeded )
	{
		if ( ent->client->latched_buttons & BUTTON_USERELOAD )
		{
			ent->client->ps.pm_flags |= PMF_RELOAD;
		}
	}
	else if ( ent->client->buttons & ( BUTTON_USE | BUTTON_USERELOAD ) )
	{
		Player_ActivateHoldCmd(ent);
	}
}

static signed int compare_use( const void *num1, const void *num2 )
{
	useList_t *a;
	useList_t *b;

	a = (useList_t *)num1;
	b = (useList_t *)num2;

	return a->score - b->score;
}

int Player_GetUseList( gentity_t *ent, useList_t *useList )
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

	static const vec3_t useRadius = { 192.0f, 192.0f, 96.0f };
	maxDist = 256.0f;
	itemEntCount = 0;

	ps = &ent->client->ps;

	G_GetPlayerViewOrigin(ent, origin);
	G_GetPlayerViewDirection(ent, forward, NULL, NULL);

	VectorAdd(ps->origin, ps->mins, playerMin);
	VectorAdd(ps->origin, ps->maxs, playerMax);

	VectorSubtract(origin, useRadius, mins);
	VectorAdd(origin, useRadius, maxs);

	num = CM_AreaEntities(mins, maxs, touch, MAX_GENTITIES, CONTENTS_DONOTENTER);
	useCount = 0;

	for ( i = 0; i < num; i++ )
	{
		hit = &g_entities[touch[i]];

		if ( ent == hit )
		{
			continue;
		}

		if ( hit->s.eType != ET_ITEM && !(hit->r.contents & CONTENTS_DONOTENTER) )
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

			useList[useCount].score = -256.0f;
			useList[useCount].ent = hit;
			useCount++;
		}
		else
		{
			VectorAdd(hit->r.absmin, hit->r.absmax, usePos);
			VectorScale(usePos, 0.5f, usePos);
			VectorSubtract(usePos, origin, useDir);

			dist = Vec3Normalize(useDir);

			if ( dist > 128.0f )
			{
				continue;
			}

			dot = DotProduct(useDir, forward);
			frac = 1.0f - (dot + 1.0f) * 0.5f;
			useList[useCount].score = frac * 256.0f;

			if ( hit->classname == scr_const.trigger_use )
			{
				useList[useCount].score -= 256.0f;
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

		VectorAdd(ent->r.absmin, ent->r.absmax, usePos);
		VectorScale(usePos, 0.5f, usePos);

		if ( ent->s.eType == ET_TURRET )
		{
			G_DObjGetWorldTagPos(ent, scr_const.tag_aim, usePos);
		}

		if ( G_TraceCapsuleComplete(origin, vec3_origin, vec3_origin, usePos, ps->clientNum, CONTENTS_SOLID | CONTENTS_GLASS) )
		{
			continue;
		}

		useList[i].score += 10000.0f;
		otherEntCount++;
	}

	qsort(useList, useCount, sizeof(useList_t), compare_use);
	useCount -= otherEntCount;

	return useCount;
}

int Player_GetItemCursorHint( gclient_t *client, gentity_t *traceEnt )
{
	gitem_t *item;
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
	}

	return hint;
}

void Player_SetTurretDropHint( gentity_t *ent )
{
	gentity_t *turret;
	playerState_t *ps;

	ps = &ent->client->ps;
	turret = &level.gentities[ps->viewlocked_entNum];

	if ( *BG_GetWeaponDef(turret->s.weapon)->dropHintString )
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
	gentity_t *traceEnt = NULL;
	int hint;
	int itemHint;
	int hintString;
	int num;
	int i;

	ps = &ent->client->ps;
	ps->cursorHint = 0;
	ps->cursorHintString = -1;
	ps->cursorHintEntIndex = ENTITYNUM_NONE;

	if ( ent->health <= 0 )
		return;

	// using binoculars
	if ( ent->client->ps.weaponstate >= WEAPON_BINOCULARS_INIT && ent->client->ps.weaponstate <= WEAPON_BINOCULARS_END )
		return;

	if ( ent->active )
	{
		if ( ps->eFlags & EF_TURRET_ACTIVE )
			Player_SetTurretDropHint(ent);
		return;
	}

	if ( ent->client->ps.pm_flags & PMF_MANTLE )
		return;

	num = Player_GetUseList(ent, useList);

	if ( !num )
		return;

	hint = 0;
	hintString = -1;

	for ( i = 0; i < num; i++ )
	{
		traceEnt = useList[i].ent;

		switch ( traceEnt->s.eType )
		{
		case ET_GENERAL:
			if ( traceEnt->classname != scr_const.trigger_use && traceEnt->classname != scr_const.trigger_use_touch )
				break;

			if ( (!traceEnt->team || traceEnt->team == ent->client->sess.cs.team)
			        && (traceEnt->trigger.singleUserEntIndex == ENTITYNUM_NONE || traceEnt->trigger.singleUserEntIndex == ent->client->ps.clientNum) )
			{
				hint = traceEnt->s.hintType;

				if ( traceEnt->s.hintType && traceEnt->s.hintString != 255 )
					hintString = traceEnt->s.hintString;
				break;
			}
			continue;

		case ET_TURRET:
			if ( !G_IsTurretUsable(traceEnt, ent) )
				continue;

			hint = traceEnt->s.weapon + 4;

			if ( *BG_GetWeaponDef(traceEnt->s.weapon)->szUseHintString )
				hintString = BG_GetWeaponDef(traceEnt->s.weapon)->iUseHintStringIndex;
			break;

		case ET_ITEM:
			itemHint = Player_GetItemCursorHint(ent->client, traceEnt);

			if ( !itemHint )
				continue;

			hint = itemHint;
			break;

		default:
			continue;
		}

		ps->cursorHintEntIndex = traceEnt->s.number;
		ps->cursorHint = hint;
		ps->cursorHintString = hintString;

		if ( !ps->cursorHint )
			ps->cursorHintEntIndex = ENTITYNUM_NONE;

		return;
	}
}

gentity_t* Player_UpdateLookAtEntityTrace( trace_t *trace, const vec3_t start, const vec3_t end,
        int passentitynum, int contentmask, unsigned char *priorityMap, vec3_t vForward )
{
	vec3_t hitPos;
	float visibility;

	G_LocationalTrace(trace, start, end, passentitynum, contentmask, priorityMap);

	if ( trace->entityNum >= ENTITYNUM_WORLD )
	{
		return NULL;
	}

	VectorMA(start, trace->fraction * 15000.0f, vForward, hitPos);

	visibility = SV_FX_GetVisibility(start, hitPos);

	if ( visibility < 0.2f )
	{
		return NULL;
	}

	return &g_entities[trace->entityNum];
}

void Player_UpdateLookAtEntity( gentity_t *ent )
{
	WeaponDef *weapDef;
	playerState_t *ps;
	gentity_t *lookAtEnt;
	trace_t trace;
	vec3_t vEyePosition;
	vec3_t vEnd;
	vec3_t vForward;
	vec3_t vDelta;
	unsigned char *priorityMap;

	ps = &ent->client->ps;
	ps->pm_flags &= ~( PMF_LOOKAT_FRIEND | PMF_LOOKAT_ENEMY );
	ent->client->pLookatEnt = NULL;

	G_GetPlayerViewOrigin(ent, vEyePosition);
	G_GetPlayerViewDirection(ent, vForward, NULL, NULL);

	if ( ps->eFlags & EF_TURRET_ACTIVE )
		weapDef = BG_GetWeaponDef(g_entities[ps->viewlocked_entNum].s.weapon);
	else
		weapDef = BG_GetWeaponDef(ent->client->ps.weapon);

	if ( ent->client->ps.weapon && weapDef->bRifleBullet )
		priorityMap = riflePriorityMap;
	else
		priorityMap = bulletPriorityMap;

	VectorMA(vEyePosition, 15000.0f, vForward, vEnd);

	lookAtEnt = Player_UpdateLookAtEntityTrace(&trace, vEyePosition, vEnd, ent->s.number,
	            CONTENTS_SOLID | CONTENTS_SKY | CONTENTS_CLIPSHOT | CONTENTS_UNKNOWN | CONTENTS_BODY | CONTENTS_TRANSLUCENT,
	            priorityMap, vForward);

	if ( !lookAtEnt )
		return;

	if ( lookAtEnt->classname == scr_const.trigger_lookat )
	{
		ent->client->pLookatEnt = lookAtEnt;
		G_Trigger(lookAtEnt, ent);

		lookAtEnt = Player_UpdateLookAtEntityTrace(&trace, vEyePosition, vEnd, ent->s.number,
		            CONTENTS_SOLID | CONTENTS_SKY | CONTENTS_CLIPSHOT | CONTENTS_UNKNOWN | CONTENTS_BODY,
		            priorityMap, vForward);

		if ( !lookAtEnt )
			return;
	}

	if ( lookAtEnt->s.eType == ET_PLAYER )
	{
		if ( trace.surfaceFlags & SURF_NOIMPACT )
			return;

		VectorSubtract(lookAtEnt->r.currentOrigin, vEyePosition, vDelta);

		if ( lookAtEnt->client->sess.cs.team == ent->client->sess.cs.team && ent->client->sess.cs.team )
		{
			if ( Vec3LengthSq(vDelta) < I_square(g_friendlyNameDist->current.value) && !ent->client->pLookatEnt )
				ent->client->pLookatEnt = lookAtEnt;

			if ( Vec3LengthSq(vDelta) < I_square(g_friendlyfireDist->current.value) )
				ps->pm_flags |= PMF_LOOKAT_FRIEND;
		}
		else if ( Vec3LengthSq(vDelta) < I_square(weapDef->enemyCrosshairRange) )
		{
			if ( !ent->client->pLookatEnt )
				ent->client->pLookatEnt = lookAtEnt;

			ps->pm_flags |= PMF_LOOKAT_ENEMY;
		}
	}
}
