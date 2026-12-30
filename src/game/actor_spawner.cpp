#include "g_local.h"

static const vec3_t g_vSpawnCheckPoints[11] =
{
	{ 0.5f, 0.5f, 0.8f },
	{ 0.5f, 0.5f, 0.5f },
	{ 0.5f, 0.5f, 0.2f },
	{ 0.0f, 0.0f, 1.0f },
	{ 0.0f, 1.0f, 1.0f },
	{ 1.0f, 1.0f, 1.0f },
	{ 1.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
};

qboolean PointCouldSeeSpawn( const vec3_t vEyePos, const vec3_t vSpawnPos, int iIgnoreEnt1, int iIgnoreEnt2 )
{
	vec3_t vDelta;
	vec3_t vCheckPos;
	int hitNum;

	VectorSubtract( vEyePos, vSpawnPos, vDelta );

	if ( Vec3LengthSq( vDelta ) * 0.685584f > level.fFogOpaqueDistSqrd )
	{
		return qfalse;
	}

	hitNum = 0;

	for ( int i = 0; i < ARRAY_COUNT( g_vSpawnCheckPoints ); i++ )
	{
		vCheckPos[0] = ( actorMaxs[0] - actorMins[0] ) * g_vSpawnCheckPoints[i][0] + vSpawnPos[0] + actorMins[0];
		vCheckPos[1] = ( actorMaxs[1] - actorMins[1] ) * g_vSpawnCheckPoints[i][1] + vSpawnPos[1] + actorMins[1];
		vCheckPos[2] = actorMaxs[2] * g_vSpawnCheckPoints[i][2] + vSpawnPos[2];
		SV_SightTrace( &hitNum, vEyePos, vec3_origin, vec3_origin, vCheckPos, iIgnoreEnt1, iIgnoreEnt2, CONTENTS_SOLID | CONTENTS_SKY );

		if ( !hitNum )
		{
			return qtrue;
		}
	}

	return qfalse;
}

gentity_t *SpawnActor( gentity_t *ent, const unsigned int targetname, enumForceSpawn forceSpawn )
{
	gentity_t *spawn;
	gentity_t *player;
	int i;
	vec3_t vEyePos;
	actor_t *pActor;
	actor_t *pSelf;
	int iTeamFlags;
	sentient_t *pEnemy;

	if ( ai_disableSpawn->current.enabled )
	{
		Com_DPrintf( "Attempted spawn prevented by ai_disableSpawn.\n" );
		return NULL;
	}

	if ( !ent->count )
	{
		return NULL;
	}

	if ( forceSpawn == CHECK_SPAWN )
	{
		if ( SpotWouldTelefrag( ent ) )
		{
			Com_DPrintf( "^3couldn't spawn from %s because spawnpoint would telefrag\n",
				ent->targetname ? SL_ConvertToString( ent->targetname ) : "<unnamed>" );
			return NULL;
		}

		if ( level.loading == LOADING_DONE )
		{
			player = G_Find( NULL, offsetof( gentity_t, classname ), scr_const.player );
			Sentient_GetEyePosition( player->sentient, vEyePos );

			if ( PointCouldSeeSpawn( vEyePos, ent->r.currentOrigin, player->s.number, ent->s.number ) )
			{
				Com_DPrintf( "^3couldn't spawn from %s because player can see spawnpoint\n",
					ent->targetname ? SL_ConvertToString( ent->targetname ) : "<unnamed>" );
				return NULL;
			}
		}
	}

	spawn = G_Spawn();
	G_DuplicateEntityFields( spawn, ent );
	G_DuplicateScriptFields( spawn, ent );
	Scr_SetString( &spawn->targetname, targetname );
	spawn->spawnflags &= ~1;

	if ( !SP_actor( spawn ) )
	{
		Com_DPrintf( "^3couldn't spawn from %s because there are no free actors\n",
			ent->targetname ? SL_ConvertToString( ent->targetname ) : "<unnamed>" );
		return NULL;
	}

	if ( !( ent->spawnflags & 8 ) )
	{
		for ( pEnemy = Sentient_FirstSentient( -1 ); pEnemy; pEnemy = Sentient_NextSentient( pEnemy, -1 ) )
		{
			Actor_GetPerfectInfo( spawn->actor, pEnemy );
		}
	}

	Actor_FinishSpawning( spawn->actor );
	pSelf = spawn->actor;
	iTeamFlags = 1 << spawn->sentient->eTeam;

	for ( pActor = Actor_FirstActor( iTeamFlags ); pActor; pActor = Actor_NextActor( pActor, iTeamFlags ) )
	{
		if ( pSelf == pActor )
		{
			continue;
		}

		for ( i = 0; i < ARRAY_COUNT( pSelf->sentientInfo ); i++ )
		{
			if ( pSelf->sentientInfo[i].lastKnownPosTime < pActor->sentientInfo[i].lastKnownPosTime )
			{
				SentientInfo_Copy( &pSelf->sentientInfo[i], &pActor->sentientInfo[i] );
			}
		}
	}

	Actor_UpdateSight( pSelf );
	Actor_UpdateThreat( pSelf );
	Actor_InitAnimScript( spawn->actor );
	Scr_AddEntity( spawn );
	Scr_Notify( ent, scr_const.spawned, 1 );

	if ( ent->count > 0 )
	{
		ent->count--;
	}

	return spawn;
}

void G_DropActorSpawnersToFloor()
{
	int i;
	int oldContents[MAX_GENTITIES];
	gentity_t *ent;
	qboolean bInSolid;
	vec3_t vOrg;

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( !ent->r.inuse )
		{
			continue;
		}

		oldContents[i] = ent->r.contents;

		if ( Path_IsDynamicBlockingEntity( ent ) )
		{
			ent->r.contents = 0;
		}
	}

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( !ent->r.inuse || ent->s.eType != ET_ACTOR_SPAWNER )
		{
			continue;
		}

		VectorCopy( ent->r.currentOrigin, vOrg );
		bInSolid = Actor_droptofloor( ent );

		if ( bInSolid )
		{
			Com_Printf( "^3Spawner at (%g %g %g) is in solid\n", vOrg[0], vOrg[1], vOrg[2] );
			ent->r.svFlags &= ~SVF_NOCLIENT;
		}
	}

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( ent->r.inuse )
		{
			ent->r.contents = oldContents[i];
		}
	}
}

qboolean SP_actor_spawner( gentity_t *pEnt )
{
	int i;

	pEnt->clipmask = 0;
	pEnt->r.contents = 0;
	pEnt->r.svFlags = SVF_NOCLIENT;
	pEnt->s.eType = ET_ACTOR_SPAWNER;
	pEnt->spawner.timestamp = -1;
	pEnt->spawner.team = 0;

	if ( !pEnt->count )
	{
		pEnt->count = 1;

		for ( i = 0; i < level.spawnVar.numSpawnVars; i++ )
		{
			if ( !I_stricmp( level.spawnVar.spawnVars[i][0], "count" ) )
			{
				pEnt->count = 0;
				break;
			}
		}
	}

	return qtrue;
}
