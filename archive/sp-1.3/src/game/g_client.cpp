#include "g_local.h"

vec3_t playerMins = { -15.0, -15.0, 0.0 };
vec3_t playerMaxs = { 15.0, 15.0, 70.0 };

/*
================
G_FinishSetupSpawnPoint
================
*/
void G_FinishSetupSpawnPoint( gentity_t *ent )
{
	trace_t trace;
	vec3_t vStart;
	vec3_t vEnd;

	VectorCopy( ent->r.currentOrigin, vStart );
	VectorCopy( ent->r.currentOrigin, vEnd );
	vEnd[2] += 128;
	G_TraceCapsule( &trace, vStart, playerMins, playerMaxs, vEnd, ent->s.number, MASK_PLAYERSOLID );
	Vec3Lerp( vStart, vEnd, trace.fraction, vStart );

	VectorCopy( vStart, vEnd );
	vEnd[2] -= 256;
	G_TraceCapsule( &trace, vStart, playerMins, playerMaxs, vEnd, ent->s.number, MASK_PLAYERSOLID );
	ent->s.groundEntityNum = trace.entityNum;
	Vec3Lerp( vStart, vEnd, trace.fraction, vStart );

	G_TraceCapsule( &trace, vStart, playerMins, playerMaxs, vStart, ent->s.number, MASK_PLAYERSOLID );
	if ( trace.allsolid )
		Com_Printf( "WARNING: Spawn point entity %i is in solid at (%i, %i, %i)\n", ent->s.number, (int)ent->r.currentOrigin[0], (int)ent->r.currentOrigin[1], (int)ent->r.currentOrigin[2] );

	G_SetOrigin( ent, vStart );
}

/*
================
G_SetupSpawnPoint
================
*/
void G_SetupSpawnPoint( gentity_t *ent )
{
	ent->nextthink = level.time + 100;
	ent->handler = ENT_HANDLER_SPAWN_POINT;
}

/*QUAKED info_player_start (1 0 0) (-16 -16 -24) (16 16 32)
equivelant to info_player_deathmatch
*/
void SP_info_player_start( gentity_t *ent )
{
	Scr_SetString( &ent->classname, scr_const.info_player_deathmatch );
	G_SetupSpawnPoint( ent );
}

/*
================
SpotWouldTelefrag
================
*/
qboolean SpotWouldTelefrag( gentity_t *spot )
{
	int i;
	int num;
	int touch[MAX_GENTITIES];
	gentity_t *hit;
	vec3_t mins;
	vec3_t maxs;

	VectorAdd( spot->r.currentOrigin, playerMins, mins );
	VectorAdd( spot->r.currentOrigin, playerMaxs, maxs );
	num = CM_AreaEntities( mins, maxs, touch, MAX_GENTITIES, CONTENTS_BODY | CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR );

	for ( i = 0; i < num; i++ )
	{
		hit = &g_entities[touch[i]];
		if ( hit->client && hit->client->ps.pm_type < PM_DEAD )
			return qtrue;
		if ( hit->actor && hit->health > 0 )
			return qtrue;
	}

	return qfalse;
}

/*
================
SelectNearestDeathmatchSpawnPoint

Find the spot that we DON'T want to use
================
*/
static gentity_t *SelectNearestDeathmatchSpawnPoint( const vec_t *from )
{
	gentity_t *spot;
	vec3_t delta;
	float dist;
	float nearestDist;
	gentity_t *nearestSpot;

	nearestDist = 999999;
	nearestSpot = NULL;
	spot = NULL;

	while ( ( spot = G_Find( spot, FOFS( classname ), scr_const.info_player_deathmatch ) ) != NULL )
	{
		VectorSubtract( spot->r.currentOrigin, from, delta );
		dist = Vec3Length( delta );
		if ( dist < nearestDist )
		{
			nearestDist = dist;
			nearestSpot = spot;
		}
	}

	return nearestSpot;
}

/*
================
SelectRandomDeathmatchSpawnPoint

go to a random point that doesn't telefrag
================
*/
#define MAX_SPAWN_POINTS 128
gentity_t *SelectRandomDeathmatchSpawnPoint()
{
	gentity_t *spot;
	int count;
	int selection;
	gentity_t *spots[MAX_SPAWN_POINTS];

	count = 0;
	spot = NULL;

	while ( ( spot = G_Find( spot, FOFS( classname ), scr_const.info_player_deathmatch ) ) != NULL )
	{
		if ( SpotWouldTelefrag( spot ) )
			continue;
		spots[count] = spot;
		count++;
	}

	if ( !count ) // no spots that won't telefrag
		return G_Find( NULL, FOFS( classname ), scr_const.info_player_deathmatch );

	selection = G_rand() % count;
	return spots[selection];
}

/*
===========
SelectSpawnPoint

Chooses a player start, deathmatch start, etc
============
*/
gentity_t *SelectSpawnPoint( const vec_t *avoidPoint, vec_t *origin, vec_t *angles )
{
	gentity_t *spot;
	gentity_t *nearestSpot;

	nearestSpot = SelectNearestDeathmatchSpawnPoint( avoidPoint );

	spot = SelectRandomDeathmatchSpawnPoint();
	if ( spot == nearestSpot )
	{
		// roll again if it would be real close to point of death
		spot = SelectRandomDeathmatchSpawnPoint();
		if ( spot == nearestSpot )
		{
			// last try
			spot = SelectRandomDeathmatchSpawnPoint();
		}
	}

	// find a single player start spot
	if ( !spot )
		Com_Error( ERR_DROP, "\x15" "Couldn't find a spawn point" );

	VectorCopy( spot->r.currentOrigin, origin );
	origin[2] += 9;
	VectorCopy( spot->r.currentAngles, angles );

	return spot;
}

/*
===========
SelectInitialSpawnPoint

Try to find a spawn point marked 'initial', otherwise
use normal spawn selection.
============
*/
gentity_t *SelectInitialSpawnPoint( vec_t *origin, vec_t *angles )
{
	gentity_t *spot;

	spot = NULL;
	while ( ( spot = G_Find( spot, FOFS( classname ), scr_const.info_player_deathmatch ) ) != NULL )
	{
		if ( spot->spawnflags & 1 )
			break;
	}

	if ( !spot || SpotWouldTelefrag( spot ) )
		return SelectSpawnPoint( vec3_origin, origin, angles );

	VectorCopy( spot->r.currentOrigin, origin );
	origin[2] += 9;
	VectorCopy( spot->r.currentAngles, angles );

	return spot;
}

/*
==================
SetClientOrigin
==================
*/
void SetClientOrigin( gentity_t *ent, const vec_t *origin )
{
	VectorCopy( origin, ent->client->ps.origin );
	ent->client->ps.origin[2] += 1;

	// toggle the teleport bit so the client knows to not lerp
	ent->client->ps.eFlags ^= EF_TELEPORT_BIT;

	// save results of pmove
	BG_PlayerStateToEntityState( &ent->client->ps, &ent->s, qtrue, PMOVE_HANDLER_SERVER );

	// use the precise origin for linking
	VectorCopy( ent->client->ps.origin, ent->r.currentOrigin );
}

/*
==================
UpdateClientDeltaAngles
==================
*/
void UpdateClientDeltaAngles( gclient_t *client )
{
	int i;
	int cmdAngle;

	for ( i = 0; i < 3; i++ )
	{
		cmdAngle = ANGLE2SHORT( client->ps.viewangles[i] );
		client->ps.delta_angles[i] = cmdAngle - client->pers.cmd.angles[i];
	}
}

/*
==================
SetClientViewAngle
==================
*/
void SetClientViewAngle( gentity_t *ent, const vec_t *angle )
{
	vec3_t newAngle;
	float fDelta;

	VectorCopy( angle, newAngle );

	// prone and turret angles are handled by their own code
	if ( ent->client->ps.pm_flags & PMF_PRONE && !( ent->client->ps.eFlags & EF_TURRET_ACTIVE ) )
	{
		// yaw
		fDelta = AngleDelta( ent->client->ps.proneDirection, newAngle[YAW] );
		fDelta = AngleNormalize180( fDelta );

		if ( fDelta > 45 || fDelta < -45 )
		{
			if ( fDelta > 45 )
				fDelta -= 45;
			else
				fDelta += 45;

			ent->client->ps.delta_angles[YAW] += ANGLE2SHORT( fDelta );

			if ( fDelta > 0 )
				newAngle[YAW] = AngleNormalize360( ent->client->ps.proneDirection - 45 );
			else
				newAngle[YAW] = AngleNormalize360( ent->client->ps.proneDirection + 45 );
		}

		// pitch
		fDelta = AngleDelta( ent->client->ps.proneTorsoPitch, newAngle[PITCH] );
		fDelta = AngleNormalize180( fDelta );

		if ( fDelta > 45 || fDelta < -15 )
		{
			if ( fDelta > 45 )
				fDelta -= 45;
			else
				fDelta += 15;

			ent->client->ps.delta_angles[PITCH] += ANGLE2SHORT( fDelta );

			if ( fDelta > 0 )
				newAngle[PITCH] = AngleNormalize180( ent->client->ps.proneTorsoPitch - 45 );
			else
				newAngle[PITCH] = AngleNormalize180( ent->client->ps.proneTorsoPitch + 15 );
		}
	}

	VectorCopy( newAngle, ent->r.currentAngles );
	VectorCopy( ent->r.currentAngles, ent->client->ps.viewangles );

	// set the delta angle
	UpdateClientDeltaAngles( ent->client );
}

/*
===========
G_GetPlayerViewOrigin
============
*/
void G_GetPlayerViewOrigin( const gentity_t *ent, vec_t *origin )
{
	gentity_t *turret;
	const playerState_t *ps;

	ps = &ent->client->ps;

	if ( ps->eFlags & EF_TURRET_ACTIVE )
	{
		turret = &g_entities[ps->viewlocked_entNum];
		if ( !G_DObjGetWorldTagPos( turret, scr_const.tag_player, origin ) )
			Com_Error( ERR_DROP, "\x15G_GetPlayerViewOrigin: Couldn't find [tag_player] on turret\n" );
		return;
	}

	VectorCopy( ps->origin, origin );
	origin[2] += ps->viewHeightCurrent;
	AddLeanToPosition( origin, ps->viewangles[YAW], ps->leanf, 16.0, 20.0 );
}

/*
==================
G_GetPlayerViewDirection
==================
*/
void G_GetPlayerViewDirection( const gentity_t *ent, vec_t *forward, vec_t *right, vec_t *up )
{
	AngleVectors( ent->client->ps.viewangles, forward, right, up );
}

/*
==================
Client_GetPushed
==================
*/
static qboolean Client_GetPushed( gentity_t *pSelf, gentity_t *pOther )
{
	vec2_t vDelta;
	float dist;
	float scale;
	gclient_t *client;

	if ( !( pOther->r.contents & ( CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR ) ) )
		return qfalse;

	client = pSelf->client;

	if ( !( client->ps.eFlags & EF_TURRET_ACTIVE ) && !pSelf->tagInfo )
	{
		if ( level.time >= client->lastTouchTime + 500 || level.time < client->inControlTime + 1000 )
		{
			Vector2Subtract( pSelf->r.currentOrigin, pOther->r.currentOrigin, vDelta );
			dist = Vec2LengthSq( vDelta );
			if ( dist >= Square( 30 ) )
				return qfalse;

			scale = ( 30 - sqrtf( dist ) ) * 1000 / 50;
			Vec2Normalize( vDelta );
			client->ps.velocity[0] = vDelta[0] * scale;
			client->ps.velocity[1] = vDelta[1] * scale;
		}

		return qtrue;
	}

	return qfalse;
}

/*
==================
Client_Touch
==================
*/
void Client_Touch( gentity_t *pSelf, gentity_t *pOther, qboolean bTouched )
{
	actor_t *actor;

	if ( !Client_GetPushed( pSelf, pOther ) )
		pSelf->client->inControlTime = level.time;
	pSelf->client->lastTouchTime = level.time;

	actor = pOther->actor;
	if ( !actor )
		return;

	if ( actor->pCloseEnt )
		return;

	if ( actor->bDontAvoidPlayer )
		return;

	if ( !( actor->Physics.iTraceMask & CONTENTS_BODY ) )
		return;

	if ( actor->eState[actor->iSimulatedStateLevel] == AIS_TURRET )
		return;

	if ( Actor_AtClaimNode( actor ) )
	{
		if ( Vec2DistanceSq( pSelf->r.currentOrigin, pSelf->sentient->oldOrigin ) >= 0.01f )
			return;

		Sentient_StealClaimNode( pSelf->sentient, pOther->sentient );
	}

	if ( ( 1 << pOther->sentient->eTeam ) & ~( 1 << Sentient_EnemyTeam( pSelf->sentient->eTeam ) ) )
		actor->pCloseEnt = pSelf;
}

/*
================
respawn
================
*/
void respawn( gentity_t *ent )
{
	const dvar_t *deadquote;

	if ( g_reloading->current.integer )
		return;

	Dvar_SetInt( g_reloading, 1 );
	level.absoluteReloadDelayTime = Sys_Milliseconds() + g_deathDelay->current.integer;

	SV_GameSendServerCommand( -1, va( "snd_fade 0 %i", g_deathDelay->current.integer ) );
	SV_GameSendServerCommand( -1, "clear_blur" );
	SV_GameSendServerCommand( -1, va( "scr_blur %i %f %i %i", g_deathDelay->current.integer, 32.0, 1, 2 ) );
	SV_GameSendServerCommand( -1, va( "time_slow %i %f %f", g_deathDelay->current.integer, 1.0f, 0.1f ) );

	deadquote = Dvar_FindVar( "ui_deadquote" );
	if ( deadquote )
		SV_GameSendServerCommand( -1, va( "opendeadscreen %s", deadquote->current.string ) );
}

/*
===========
ClientConnect

Called when a player begins connecting to the server.
Called again for every map change or tournement restart.

Return NULL if the client should be allowed, otherwise return
a string with the reason for denial.
============
*/
char *ClientConnect( int clientNum )
{
	gclient_t *client;
	gentity_t *ent;
	sentient_t *sentient;

	Path_InitPaths();

	ent = &g_entities[clientNum];
	client = &level.clients[clientNum];

	memset( client, 0, sizeof( *client ) );

	client->pers.connected = CON_CONNECTING;
	client->pers.maxHealth = g_player_maxhealth->current.integer;
	client->ps.stats[STAT_MAX_HEALTH] = client->pers.maxHealth;
	client->ps.clientNum = (unsigned short)clientNum;

	G_InitGentity( ent );

	ent->handler = ENT_HANDLER_CLIENT;
	ent->client = client;

	sentient = Sentient_Alloc();
	if ( !sentient )
		Com_Error( ERR_DROP, "\x15No sentient for player.\n" );

	ent->sentient = sentient;
	sentient->ent = ent;
	sentient->eTeam = TEAM_ALLIES;

	return NULL;
}

/*
===========
ClientBegin

called when a client has finished connecting, and is ready
to be placed into the level.
============
*/
void ClientBegin( int clientNum )
{
	level.clients[clientNum].pers.connected = CON_CONNECTED;
	ClientSpawn( &g_entities[clientNum] );
}

/*
===========
ClientSpawn

Called every time a client is placed fresh in the world:
after the first ClientBegin, and after each respawn
Initializes all non-persistant parts of playerState
============
*/
void ClientSpawn( gentity_t *ent )
{
	vec3_t spawn_origin;
	vec3_t spawn_angles;
	gclient_t *client;
	clientPersistent_t saved;
	int flags;
	int savedViewmodelIndex;

	client = ent->client;

	// find a spawn point
	SelectInitialSpawnPoint( spawn_origin, spawn_angles );

	// toggle the teleport bit so the client knows to not lerp
	flags = client->ps.eFlags & EF_TELEPORT_BIT;
	flags ^= EF_TELEPORT_BIT;

	// clear everything but the persistant data
	saved = client->pers;
	savedViewmodelIndex = client->ps.viewmodelIndex;

	memset( client, 0, sizeof( *client ) );

	client->pers = saved;
	client->ps.viewmodelIndex = savedViewmodelIndex;
	client->ps.viewlocked_entNum = ENTITYNUM_NONE;

	client->ps.stats[STAT_MAX_HEALTH] = client->pers.maxHealth;
	client->ps.eFlags = flags;

	ent->s.groundEntityNum = ENTITYNUM_NONE;
	ent->takedamage = qtrue;
	Scr_SetString( &ent->classname, scr_const.player );
	ent->r.contents = CONTENTS_BODY;
	ent->clipmask = MASK_PLAYERSOLID;
	ent->flags = FL_SUPPORTS_LINKTO | FL_OBSTACLE;

	VectorCopy( playerMins, ent->r.mins );
	VectorCopy( playerMaxs, ent->r.maxs );

	VectorCopy( ent->r.mins, client->ps.mins );
	VectorCopy( ent->r.maxs, client->ps.maxs );

	client->ps.viewHeightTarget = 60;
	client->ps.viewHeightCurrent = 60;
	client->ps.viewHeightLerpTime = 0;
	client->ps.viewHeightLerpPosAdj = 0;

	// health will count down towards max_health
	ent->health = client->ps.stats[STAT_HEALTH] = client->ps.stats[STAT_MAX_HEALTH];

	G_SetOrigin( ent, spawn_origin );
	VectorCopy( spawn_origin, client->ps.origin );

	// the respawned flag will be cleared after the attack and jump keys come up
	client->ps.pm_flags |= PMF_RESPAWNED;

	SV_GetUsercmd( client - level.clients, &client->pers.cmd );
	SetClientViewAngle( ent, spawn_angles );

	SV_LinkEntity( ent );

	// don't allow full run speed for a bit
	client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	client->ps.pm_time = 100;

	client->respawnTime = level.time;
	client->latched_buttons = 0;
	client->useHoldEntity = ENTITYNUM_NONE;
	client->invulnerableEnabled = true;

	// run a client frame to drop exactly to the floor,
	// initialize animations and other things
	client->ps.commandTime = level.time - 200;
	ClientThink( ent - g_entities );

	// positively link the client, even if the command times are weird
	BG_PlayerStateToEntityState( &client->ps, &ent->s, qtrue, PMOVE_HANDLER_SERVER );
	VectorCopy( client->ps.origin, ent->r.currentOrigin );
	VectorCopy( client->ps.origin, ent->sentient->oldOrigin );
	SV_LinkEntity( ent );

	// run the presend to set anything else
	ClientEndFrame( ent );

	// clear entity state values
	BG_PlayerStateToEntityState( &client->ps, &ent->s, qtrue, PMOVE_HANDLER_SERVER );
}

/*
================
HeadHitEnt_Pain
================
*/
void HeadHitEnt_Pain( gentity_t *pSelf, gentity_t *pAttacker, int iDamage, const vec_t *vPoint, const int iMod, const vec_t *vDir, int hitLoc )
{
	gentity_t *pPlyr;

	pSelf->health = 99999;

	pPlyr = &g_entities[pSelf->r.ownerNum];
	if ( pPlyr->takedamage )
		G_Damage( pPlyr, pAttacker, pAttacker, vDir, vPoint, iDamage, 0, iMod, hitLoc );
}

/*
================
HeadHitEnt_Die
================
*/
void HeadHitEnt_Die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath, int iWeapon, const vec_t *vDir, int hitLoc )
{
	HeadHitEnt_Pain( self, attacker, damage, self->r.currentOrigin, meansOfDeath, vDir, hitLoc );
}

/*
================
G_UpdateHeadHitEnt
================
*/
void G_UpdateHeadHitEnt( gentity_t *pSelf )
{
	vec3_t vOrg;
	gentity_t *ent;

	G_GetPlayerViewOrigin( pSelf, vOrg );

	if ( !pSelf->client->pHitHitEnt )
	{
		pSelf->client->pHitHitEnt = G_Spawn();
		ent = pSelf->client->pHitHitEnt;

		VectorSet( ent->r.mins, -8, -8, -8 );
		VectorSet( ent->r.maxs, 8, 8, 8 );
		ent->r.contents = CONTENTS_CLIPSHOT | CONTENTS_MISSILECLIP;
		ent->r.ownerNum = pSelf->s.number;
		ent->handler = ENT_HANDLER_HEAD_HIT;
		ent->health = 99999;
		ent->takedamage = qtrue;
	}
	else
	{
		ent = pSelf->client->pHitHitEnt;
	}

	G_SetOrigin( ent, vOrg );
	SV_LinkEntity( ent );
}

/*
================
G_RemoveHeadHitEnt
================
*/
void G_RemoveHeadHitEnt( gentity_t *pSelf )
{
	if ( pSelf->client->pHitHitEnt )
	{
		G_FreeEntity( pSelf->client->pHitHitEnt );
		pSelf->client->pHitHitEnt = NULL;
	}
}
