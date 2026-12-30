#define SCE_CONST const
#include "g_local.h"


/*
===============
G_DamageFeedback

Called just before a snapshot is sent to the given player.
Totals up all damage and generates both the player_state_t
damage values to that client for pain blends and kicks, and
global pain sound events for all clients.
===============
*/
void P_DamageFeedback( gentity_t *player )
{
	gclient_t *client;
	int count;
	vec3_t angles;

	client = player->client;

	if ( client->ps.pm_type >= PM_DEAD )
		return;

	// total points of damage shot at the player this frame
	client->ps.damageCount = 0;
	if ( client->damage_blood <= 0 || client->pers.maxHealth <= 0 )
		return;

	count = 100 * client->damage_blood / client->pers.maxHealth;
	if ( count > 127 )
		count = 127;

	// send the information to the client
	client->ps.aimSpreadScale += count;
	if ( client->ps.aimSpreadScale > 255 )
		client->ps.aimSpreadScale = 255;

	// world damage (falling, slime, etc) uses a special code
	// to make the blend blob centered instead of positional
	if ( client->damage_fromWorld )
	{
		client->ps.damagePitch = 255;
		client->ps.damageYaw = 255;
		client->damage_fromWorld = 0;
	}
	else
	{
		vectoangles( client->damage_from, angles );
		client->ps.damagePitch = angles[PITCH] / 360.0f * 256.0f;
		client->ps.damageYaw = angles[YAW] / 360.0f * 256.0f;
	}

	client->ps.damageEvent++; // Ridah, always increment this since we do multiple view damage anims
	client->ps.damageCount = count;

	//
	// clear totals
	//
	client->damage_blood = 0;
}

/*
===============
G_SetClientSound
===============
*/
void G_SetClientSound( gentity_t *ent )
{
	ent->s.loopSound = 0;
}

/*
==============
G_TouchEnts
==============
*/
void G_TouchEnts( gentity_t *ent, int numtouch, int *touchents )
{
	int i;
	int j;
	gentity_t *other;
	fn_touch touch;

	for ( i = 0; i < numtouch; i++ )
	{
		for ( j = 0; j < i; j++ )
		{
			if ( touchents[j] == touchents[i] )
				break;
		}
		if ( j != i )
			continue;   // duplicated

		other = &g_entities[touchents[i]];

		if ( Scr_IsSystemActive( 1 ) )
		{
			Scr_AddEntity( other );
			Scr_Notify( ent, scr_const.touch, 1 );

			Scr_AddEntity( ent );
			Scr_Notify( other, scr_const.touch, 1 );
		}

		touch = entityHandlers[ent->handler].touch;
		if ( touch )
			touch( ent, other, qtrue );

		touch = entityHandlers[other->handler].touch;
		if ( touch )
			touch( other, ent, qtrue );
	}
}

/*
==============
ClientImpacts
==============
*/
void ClientImpacts( gentity_t *ent, pmove_t *pm )
{
	G_TouchEnts( ent, pm->numtouch, pm->touchents );
}

/*
============
G_DoTouchTriggers

Find all trigger entities that ent's current position touches.
============
*/
void G_DoTouchTriggers( gentity_t *ent )
{
	int i;
	int num;
	int touch[MAX_GENTITIES];
	gentity_t *hit;
	vec3_t vOrigin;
	vec3_t mins;
	vec3_t maxs;
	int contents;
	fn_touch entTouch;
	fn_touch hitTouch;
	static const vec3_t range = { 40, 40, 52 };

	if ( ent->scr_vehicle )
	{
		contents = CONTENTS_LAVA;
	}
	else if ( !ent->sentient )
	{
		contents = CONTENTS_DONOTENTER_LARGE;
	}
	else if ( ent->client )
	{
		contents = CONTENTS_TRIGGER;
	}
	else if ( ent->sentient->eTeam == TEAM_AXIS )
	{
		contents = CONTENTS_TELEPORTER;
	}
	else if ( ent->sentient->eTeam == TEAM_ALLIES )
	{
		contents = CONTENTS_JUMPPAD;
	}
	else if ( ent->sentient->eTeam == TEAM_NEUTRAL )
	{
		contents = CONTENTS_CLUSTERPORTAL;
	}
	else
	{
		return;
	}

	VectorCopy( ent->r.currentOrigin, vOrigin );
	VectorSubtract( vOrigin, range, mins );
	VectorAdd( vOrigin, range, maxs );

	num = CM_AreaEntities( mins, maxs, touch, MAX_GENTITIES, contents );

	// can't use ent->absmin, because that has a one unit pad
	VectorAdd( vOrigin, ent->r.mins, mins );
	VectorAdd( vOrigin, ent->r.maxs, maxs );

	ShrinkBoundsToHeight( mins, maxs );
	entTouch = entityHandlers[ent->handler].touch;

	for ( i = 0; i < num; i++ )
	{
		hit = &g_entities[touch[i]];
		hitTouch = entityHandlers[hit->handler].touch;

		if ( !hitTouch && !entTouch )
			continue;

		// use seperate code for determining if an item is picked up
		// so you don't have to actually contact its bounding box
		if ( hit->s.eType == ET_ITEM )
		{
			if ( !ent->client || !BG_PlayerTouchesItem( &ent->client->ps, &hit->s, level.time ) )
				continue;
		}
		else
		{
			if ( !SV_EntityContact( mins, maxs, hit ) )
				continue;
		}

		if ( Scr_IsSystemActive( 1 ) )
		{
			Scr_AddEntity( ent );
			Scr_Notify( hit, scr_const.touch, 1 );

			Scr_AddEntity( hit );
			Scr_Notify( ent, scr_const.touch, 1 );
		}

		if ( hitTouch )
			hitTouch( hit, ent, qtrue );

		if ( ent->actor && entTouch )
			entTouch( ent, hit, qtrue );
	}
}

/*
================
ClientEvents

Events will be passed on to the clients for presentation,
but any server game effects are handled here
================
*/
void ClientEvents( gentity_t *ent, int oldEventSequence )
{
	int i;
	int event;
	int eventParm;
	gclient_t *client;
	float damage;
	vec3_t vSentientPos;
	team_t eEnemyTeam;

	client = ent->client;

	if ( oldEventSequence < client->ps.eventSequence - MAX_EVENTS )
		oldEventSequence = client->ps.eventSequence - MAX_EVENTS;

	for ( i = oldEventSequence; i < client->ps.eventSequence; i++ )
	{
		event = client->ps.events[ i & ( MAX_EVENTS - 1 ) ];
		eventParm = client->ps.eventParms[ i & ( MAX_EVENTS - 1 ) ];

		if ( event >= EV_LANDING_PAIN_DEFAULT && event < EV_FOLIAGE_SOUND )
		{
			if ( ent->s.eType != ET_PLAYER )
				return; // not in the player model

			if ( eventParm >= 100 )
				damage = 1.1f;
			else
				damage = eventParm * 0.0099999998f;

			if ( damage )
				G_Damage( ent, NULL, NULL, NULL, NULL, client->ps.stats[STAT_MAX_HEALTH] * damage, 0, MOD_FALLING, HITLOC_NONE );

			continue;
		}

		switch ( event )
		{
		case EV_FIRE_WEAPON:
		case EV_FIRE_WEAPONB:
		case EV_FIRE_WEAPON_LASTSHOT:
		case EV_FIRE_WEAPON_MG42:
		case EV_FIRE_QUADBARREL_1:
		case EV_FIRE_QUADBARREL_2:
			FireWeapon( ent );
			break;
		case EV_FIRE_MELEE:
			FireWeaponMelee( ent );
			break;
		case EV_USE_OFFHAND:
			G_UseOffHand( ent );
			break;
		case EV_BINOCULAR_ENTER:
			Scr_Notify( ent, scr_const.binocular_enter, 0 );
			break;
		case EV_BINOCULAR_EXIT:
			Scr_Notify( ent, scr_const.binocular_exit, 0 );
			break;
		case EV_BINOCULAR_FIRE:
			Scr_Notify( ent, scr_const.binocular_fire, 0 );
			break;
		case EV_BINOCULAR_RELEASE:
			Scr_Notify( ent, scr_const.binocular_release, 0 );
			break;
		case EV_BINOCULAR_DROP:
			Scr_Notify( ent, scr_const.binocular_drop, 0 );
			break;
		case EV_GRENADE_SUICIDE:
			if ( !ent->client )
				break;

			if ( ent->flags & ( FL_GODMODE | FL_DEMI_GODMODE ) )
				break;

			ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;
			player_die( ent, ent, ent, 100000, MOD_SUICIDE, WP_NONE, NULL, HITLOC_NONE );
			break;
		case EV_FOLIAGE_SOUND:
		case EV_PREP_OFFHAND:
		case EV_SWITCH_OFFHAND:
			break;
		default:
			// a crouched or aiming player is not heard
			if ( ent->client->ps.pm_flags & PMF_DUCKED )
				break;
			if ( ent->client->pers.cmd.buttons & BUTTON_ADS )
				break;

			if ( ( event >= EV_FOOTSTEP_RUN_DEFAULT && event < EV_FOOTSTEP_WALK_DEFAULT )
			  || ( event >= EV_FOOTSTEP_WALK_DEFAULT && event < EV_FOOTSTEP_PRONE_DEFAULT )
			  || ( event >= EV_JUMP_DEFAULT && event < EV_LANDING_DEFAULT )
			  || ( event >= EV_LANDING_DEFAULT && event < EV_LANDING_PAIN_DEFAULT )
			  || ( event >= EV_LANDING_PAIN_DEFAULT && event < EV_FOLIAGE_SOUND ) )
			{
				if ( !ent->sentient )
					break;

				eEnemyTeam = Sentient_EnemyTeam( ent->sentient->eTeam );
				if ( eEnemyTeam == TEAM_FREE )
					break;

				int iTeamFlags = 1 << eEnemyTeam;
				Sentient_GetOrigin( ent->sentient, vSentientPos );
				if ( event >= EV_FOOTSTEP_WALK_DEFAULT && event < EV_FOOTSTEP_PRONE_DEFAULT )
					Actor_BroadcastPointEvent( ent, AI_EV_FOOTSTEP_LITE, iTeamFlags, vSentientPos, 0 );
				else
					Actor_BroadcastPointEvent( ent, AI_EV_FOOTSTEP, iTeamFlags, vSentientPos, 0 );
			}
			break;
		}
	}
}

/*
================
Client_ClaimNode
================
*/
static void Client_ClaimNode( gentity_t *ent )
{
	pathnode_t *pBestNode;
	vec3_t myPos;
	vec3_t ownerPos;

	pBestNode = Sentient_NearestNode( ent->sentient );
	Sentient_GetOrigin( ent->sentient, myPos );

	if ( pBestNode && Vec2DistanceSq( pBestNode->constant.vOrigin, myPos ) > Square( 32 ) )
		pBestNode = NULL;

	if ( pBestNode == ent->sentient->pClaimedNode )
		return;

	if ( ent->sentient->pClaimedNode )
	{
		if ( ent->client->pLookatEnt && ent->client->pLookatEnt->actor && !ent->client->pLookatEnt->sentient->pClaimedNode )
			Path_RelinquishNodeSoon( ent->sentient );
		else
			Path_RelinquishNodeNow( ent->sentient );
	}

	if ( !pBestNode )
		return;

	if ( pBestNode->dynamic.pOwner )
	{
		if ( pBestNode->dynamic.pOwner == ent->sentient )
			return;

		Sentient_GetOrigin( pBestNode->dynamic.pOwner, ownerPos );
		if ( Vec2DistanceSq( ownerPos, pBestNode->constant.vOrigin ) < Square( 15 ) )
			return;
	}

	Path_ForceClaimNode( pBestNode, ent->sentient );
}

/*
========================
G_PlayerStateToEntityStateExtrapolate

This is done after each set of usercmd_t on the server,
and after local prediction on the client
========================
*/
static void G_PlayerStateToEntityStateExtrapolate( playerState_t *ps, entityState_t *s, int time, qboolean snap )
{
	int i;
	int j;
	byte event;

	s->pos.trType = TR_LINEAR_STOP;
	VectorCopy( ps->origin, s->pos.trBase );
	// set the trDelta for flag direction and linear prediction
	VectorCopy( ps->velocity, s->pos.trDelta );
	// set the time for linear prediction
	s->pos.trTime = time;
	// set maximum extra polation time
	s->pos.trDuration = 50; // 1000 / sv_fps (default = 20)

	s->apos.trType = TR_INTERPOLATE;
	VectorCopy( ps->viewangles, s->apos.trBase );

	s->angles2[YAW] = (float)ps->movementDir;
	s->eFlags = ps->eFlags;

	if ( ps->entityEventSequence - ps->eventSequence < 0 )
	{
		if ( ps->eventSequence - ps->entityEventSequence > MAX_EVENTS )
			ps->entityEventSequence = ps->eventSequence - MAX_EVENTS;

		s->eventParm = ps->eventParms[ ps->entityEventSequence & ( MAX_EVENTS - 1 ) ];
		ps->entityEventSequence++;
	}
	else
	{
		s->eventParm = 0;
	}

	if ( ps->oldEventSequence - ps->eventSequence > 0 )
		ps->oldEventSequence = ps->eventSequence;

	// Ridah, now using a circular list of events for all entities
	// add any new events that have been added to the playerState_t
	// (possibly overwriting entityState_t events)
	for ( i = ps->oldEventSequence; i != ps->eventSequence; i++ )
	{
		event = ps->events[ i & ( MAX_EVENTS - 1 ) ];

		for ( j = 0; singleClientEvents[j] > 0; j++ )
		{
			if ( singleClientEvents[j] == event )
				break;
		}

		if ( singleClientEvents[j] >= 0 )
			continue;

		s->events[ s->eventSequence & ( MAX_EVENTS - 1 ) ] = event;
		s->eventParms[ s->eventSequence & ( MAX_EVENTS - 1 ) ] = ps->eventParms[ i & ( MAX_EVENTS - 1 ) ];
		s->eventSequence++;
	}
	ps->oldEventSequence = ps->eventSequence;

	s->weapon = ps->weapon;
	s->groundEntityNum = ps->groundEntityNum;
	s->eType = ET_PLAYER;
}

/*
==============
ClientThink_real

This will be called once for each client frame, which will
usually be a couple times for each server frame on fast clients.
==============
*/
void ClientThink_real( gentity_t *ent )
{
	gclient_t *client;
	pmove_t pm;
	int oldEventSequence;
	usercmd_t *ucmd;

	client = ent->client;
	ucmd = &ent->client->pers.cmd;

	// freezeControls func
	if ( client->bFrozen || client->linkAnglesLocked )
		client->ps.pm_flags |= PMF_FROZEN;
	else
		client->ps.pm_flags &= ~PMF_FROZEN;

	if ( client->noclip )
		client->ps.pm_type = PM_NOCLIP;
	else if ( client->ufo )
		client->ps.pm_type = PM_UFO;
	else if ( client->ps.stats[STAT_HEALTH] <= 0 )
		client->ps.pm_type = ent->tagInfo ? PM_DEAD_LINKED : PM_DEAD;
	else
		client->ps.pm_type = ent->tagInfo ? PM_NORMAL_LINKED : PM_NORMAL;

	client->ps.gravity = I_fround( g_gravity->current.decimal );
	client->ps.speed = g_speed->current.integer;

	client->currentAimSpreadScale = client->ps.aimSpreadScale / 255.0f;

	// set up for pmove
	oldEventSequence = client->ps.eventSequence;

	memset( &pm, 0, sizeof( pm ) );
	pm.ps = &client->ps;
	pm.cmd = *ucmd;
	pm.oldcmd = client->pers.oldcmd;

	if ( pm.ps->pm_type >= PM_DEAD )
		pm.tracemask = MASK_PLAYERSOLID & ~( CONTENTS_BODY | CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR );
	else
		pm.tracemask = ent->clipmask;

	pm.handler = PMOVE_HANDLER_SERVER;

	Pmove( &pm );

	// save results of pmove
	if ( ent->client->ps.eventSequence != oldEventSequence )
		ent->r.eventTime = level.time;

	G_PlayerStateToEntityStateExtrapolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, qtrue );

	VectorCopy( ent->s.pos.trBase, ent->r.currentOrigin );

	VectorCopy( pm.mins, ent->r.mins );
	VectorCopy( pm.maxs, ent->r.maxs );

	// execute client events
	ClientEvents( ent, oldEventSequence );

	// link entity now, after any personal teleporters have been used
	SV_LinkEntity( ent );

	// NOTE: now copy the exact origin over otherwise clients can be snapped into solid
	VectorCopy( ent->client->ps.origin, ent->r.currentOrigin );

	VectorClear( ent->r.currentAngles );
	ent->r.currentAngles[YAW] = ent->client->ps.viewangles[YAW];

	// touch other objects
	ClientImpacts( ent, &pm );

	if ( level.time >= client->lastTouchTime + 500 )
		client->inControlTime = level.time;

	// save results of triggers and client events
	if ( ent->client->ps.eventSequence != oldEventSequence )
		ent->r.eventTime = level.time;

	// swap and latch button actions
	client->oldbuttons = client->buttons;
	client->buttons = ucmd->buttons;
	client->latched_buttons = client->buttons & ~client->oldbuttons;
	client->buttonsSinceLastFrame |= client->latched_buttons;

	client->fGunPitch = ucmd->gunPitch;
	client->fGunYaw = ucmd->gunYaw;
	client->fGunXOfs = ucmd->gunXOfs;
	client->fGunYOfs = ucmd->gunYOfs;
	client->fGunZOfs = ucmd->gunZOfs;

	Player_UpdateActivate( ent );

	if ( client->ps.pm_type >= PM_DEAD && level.time > client->respawnTime )
		respawn( ent );
}

/*
==================
ClientThink

A new command has arrived from the client
==================
*/
void ClientThink( int clientNum )
{
	gentity_t *ent;

	ent = &g_entities[clientNum];
	ent->client->pers.oldcmd = ent->client->pers.cmd;
	SV_GetUsercmd( clientNum, &ent->client->pers.cmd );

	ClientThink_real( ent );

	if ( ent->client->ps.leanf )
	{
		G_UpdateHeadHitEnt( ent );
	}
	else if ( ent->client->pHitHitEnt )
	{
		G_FreeEntity( ent->client->pHitHitEnt );
		ent->client->pHitHitEnt = NULL;
	}
}

/*
==============
ClientEndFrame

Called at the end of each server frame for each connected client
==============
*/
void ClientEndFrame( gentity_t *ent )
{
	if ( ent->client->ps.eFlags & EF_TURRET_ACTIVE )
		turret_think_client( &level.gentities[ent->client->ps.viewlocked_entNum] );

	if ( !ent->client->noclip && !ent->client->ufo )
	{
		if ( ent->tagInfo )
		{
			ent->client->ps.pm_type = ent->client->ps.stats[STAT_HEALTH] <= 0 ? PM_DEAD_LINKED : PM_NORMAL_LINKED;
			G_SetPlayerFixedLink( ent );
			VectorCopy( ent->r.currentOrigin, ent->client->ps.origin );
		}
		else
		{
			ent->client->prevLinkAnglesSet = false;
			if ( ent->client->ps.pm_type == PM_NORMAL_LINKED || ent->client->ps.pm_type == PM_DEAD_LINKED )
				ent->client->ps.pm_type--;
		}
	}

	Sentient_UpdateActualChainPos( ent->sentient );

	if ( ent->client->ps.commandTime && level.time > 500 )
	{
		Player_UpdateLookAtEntity( ent );
		Player_UpdateCursorHints( ent );
	}

	// apply all the damage taken this frame
	P_DamageFeedback( ent );

	ent->client->ps.stats[STAT_HEALTH] = ent->health;

	G_SetClientSound( ent );

	G_PlayerStateToEntityStateExtrapolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, qtrue );

	if ( BG_GetWeaponDef( ent->client->ps.weapon )->weaponType == WEAPTYPE_GRENADE )
	{
		if ( ent->client->ps.grenadeTimeLeft && ent->client->ps.grenadeTimeLeft < 3000 )
			Actor_BroadcastPointEvent( ent, AI_EV_GRENADE_COOK, 0, ent->client->ps.origin, 0 );
	}

	ent->client->buttonsSinceLastFrame = 0;
}

/*
==============
G_GetPlayer
==============
*/
gentity_t *G_GetPlayer()
{
	return level.gentities;
}

/*
==============
G_UpdatePlayer
==============
*/
void G_UpdatePlayer( gentity_t *ent )
{
	if ( !ent->r.inuse )
		return;

	CL_WritePacket();
	Sentient_UpdatePlayerTrail( ent );
}

/*
==============
G_UpdatePlayerTriggers
==============
*/
void G_UpdatePlayerTriggers( gentity_t *ent )
{
	bool originChanged;

	if ( !ent->r.inuse )
		return;

	ent->client->playerMoved = Vec2DistanceSq( ent->r.currentOrigin, ent->sentient->oldOrigin ) >= 0.01f;

	originChanged = !VectorCompare( ent->r.currentOrigin, ent->sentient->oldOrigin );
	VectorCopy( ent->r.currentOrigin, ent->sentient->oldOrigin );

	if ( Sentient_NearestNodeDirty( ent->sentient, originChanged ) )
		Sentient_InvalidateNearestNode( ent->sentient );

	Client_ClaimNode( ent );
	Sentient_BanNearNodes( ent->sentient );

	// dead clients don't activate triggers!
	if ( !ent->client->noclip && !ent->client->ufo && ent->client->ps.pm_type < PM_DEAD )
		G_DoTouchTriggers( ent );
}
