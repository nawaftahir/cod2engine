#include "../qcommon/qcommon.h"
#include "g_local.h"

struct ai_event_info_t
{
	const char *pszName;
	float fDefaultRadiusSqrd;
};

static const ai_event_info_t g_ai_event_info[AI_EV_NUM_EVENTS] =
{
	{ NULL, 0.0f },
	{ NULL, 0.0f },
	{ "footstep", 512.0f * 512.0f },
	{ "footsteplite", 256.0f * 256.0f },
	{ "new_enemy", 1024.0f * 1024.0f },
	{ "pain", 512.0f * 512.0f },
	{ "death", 1024.0f * 1024.0f },
	{ "grenade_cook", 512.0f * 512.0f },
	{ "grenade_ping", 512.0f * 512.0f },
	{ "projectile_ping", 512.0f * 512.0f },
	{ "gunshot", 2048.0f * 2048.0f },
	{ "explosion", 4096.0f * 4096.0f },
	{ "door_open", 512.0f * 512.0f },
	{ "door_kick", 1024.0f * 1024.0f },
	{ NULL, 0.0f },
	{ NULL, 0.0f },
	{ "bullet", 128.0f * 128.0f },
	{ "projectile_impact", 512.0f * 512.0f },
	{ NULL, 0.0f },
	{ NULL, 0.0f },
	{ "badplacearc", 256.0f * 256.0f },
	{ NULL, 0.0f },
};

float Actor_EventDefaultRadiusSqrd( ai_event_t eType )
{
	return g_ai_event_info[eType].fDefaultRadiusSqrd;
}

const char *Actor_NameForEvent( ai_event_t eType )
{
	return g_ai_event_info[eType].pszName;
}

ai_event_t Actor_EventForName( const char *name )
{
	unsigned int i;

	for ( i = 0; i < ARRAY_COUNT( g_ai_event_info ); i++ )
	{
		if ( g_ai_event_info[i].pszName && !I_stricmp(name, g_ai_event_info[i].pszName) )
		{
			return (ai_event_t)i;
		}
	}

	return (ai_event_t)0;
}

void __fastcall Actor_GetPerfectInfo( actor_t *self, sentient_t *pOther )
{
	Actor_UpdateLastKnownPos(self, pOther);
}

void __fastcall Actor_WasAttackedBy( actor_t *self, sentient_t *pOther )
{
	self->sentientInfo[pOther - level.sentients].iLastAttackMeTime = level.time;
}

void __fastcall Actor_BroadcastTeamEvent( sentient_t *sentient, ai_event_t eType )
{
	Actor_BroadcastPointEvent(sentient->ent, eType, 1 << sentient->eTeam, sentient->ent->r.currentOrigin, 0.0f);
}

void __fastcall Actor_BroadcastPointEvent( gentity_t *originator, ai_event_t eType, int iTeamFlags, const float *vOrigin, float fRadiusSqrd )
{
	team_t eEnemyTeam;
	actor_t *pActor;
	float fDistSqrd;

	if ( !iTeamFlags )
	{
		if ( !originator->sentient )
		{
			return;
		}
		eEnemyTeam = Sentient_EnemyTeam(originator->sentient->eTeam);
		if ( eEnemyTeam == TEAM_FREE )
		{
			return;
		}
		iTeamFlags = 1 << eEnemyTeam;
	}

	if ( fRadiusSqrd == 0.0f )
	{
		fRadiusSqrd = Actor_EventDefaultRadiusSqrd(eType);
	}

	for ( pActor = Actor_FirstActor(iTeamFlags); pActor; pActor = Actor_NextActor(pActor, iTeamFlags) )
	{
		vec3_t vDelta;
		VectorSubtract(pActor->ent->r.currentOrigin, vOrigin, vDelta);
		fDistSqrd = Vec3LengthSq(vDelta);
		if ( fDistSqrd <= fRadiusSqrd )
		{
			Actor_ReceivePointEvent(pActor, originator, eType, vOrigin, fDistSqrd, fRadiusSqrd);
		}
	}
}

void __fastcall Actor_BroadcastLineEvent( gentity_t *originator, ai_event_t eType, int iTeamFlags, const float *vStart, const float *vEnd, float fRadiusSqrd )
{
	team_t eEnemyTeam;
	actor_t *pActor;
	vec3_t vLine;
	vec3_t vClosest;
	float fLineLenSqrd;
	float fScaledDist;
	float fDistSqrd;

	if ( !iTeamFlags )
	{
		if ( !originator->sentient )
		{
			return;
		}
		eEnemyTeam = Sentient_EnemyTeam(originator->sentient->eTeam);
		if ( eEnemyTeam == TEAM_FREE )
		{
			return;
		}
		iTeamFlags = 1 << eEnemyTeam;
	}

	if ( fRadiusSqrd == 0.0f )
	{
		fRadiusSqrd = Actor_EventDefaultRadiusSqrd(eType);
	}

	VectorSubtract(vEnd, vStart, vLine);
	fLineLenSqrd = Vec3LengthSq(vLine);

	for ( pActor = Actor_FirstActor(iTeamFlags); pActor; pActor = Actor_NextActor(pActor, iTeamFlags) )
	{
		vec3_t vDelta;
		VectorSubtract(pActor->ent->r.currentOrigin, vStart, vDelta);
		fScaledDist = DotProduct(vDelta, vLine);
		if ( fScaledDist >= 0.0f )
		{
			if ( fScaledDist >= fLineLenSqrd )
			{
				VectorCopy(vEnd, vClosest);
			}
			else
			{
				VectorMA(vStart, fScaledDist / fLineLenSqrd, vLine, vClosest);
			}

			VectorSubtract(pActor->ent->r.currentOrigin, vClosest, vDelta);
			fDistSqrd = Vec3LengthSq(vDelta);
			if ( fDistSqrd <= fRadiusSqrd )
			{
				Actor_ReceiveLineEvent(pActor, originator, eType, vStart, vEnd, vClosest, fDistSqrd, fRadiusSqrd);
			}
		}
	}
}

void __fastcall Actor_ReceiveArcEvent( actor_t *self, gentity_t *originator, ai_event_t eventType, const float *origin, float dist, float radius, float angle0, float angle1, float halfHeight );

void __fastcall Actor_BroadcastArcEvent( gentity_t *originator, ai_event_t eventType, int teamFlags, const float *origin, float radius, float angle0, float angle1, float halfHeight )
{
	team_t eEnemyTeam;
	actor_t *actor;
	vec3_t originDelta;
	float dist;

	if ( angle0 == angle1 )
	{
		return;
	}

	if ( !teamFlags )
	{
		if ( !originator->sentient )
		{
			return;
		}
		eEnemyTeam = Sentient_EnemyTeam(originator->sentient->eTeam);
		if ( eEnemyTeam == TEAM_FREE )
		{
			return;
		}
		teamFlags = 1 << eEnemyTeam;
	}

	for ( actor = Actor_FirstActor(teamFlags); actor; actor = Actor_NextActor(actor, teamFlags) )
	{
		VectorSubtract(actor->ent->r.currentOrigin, origin, originDelta);
		dist = Vec3Normalize(originDelta);
		if ( IsPosInsideArc(actor->ent->r.currentOrigin, 15.0f, origin, radius, angle0, angle1, halfHeight) )
		{
			Actor_ReceiveArcEvent(actor, originator, eventType, origin, dist, radius, angle0, angle1, halfHeight);
		}
	}
}

static void Actor_EventFootstep( actor_t *self, sentient_t *originator )
{
	Actor_UpdateLastKnownPos(self, originator);
}

static void __fastcall Actor_EventNewEnemy( actor_t *self, sentient_t *originator )
{
	actor_t *otherActor;
	int iEnemy;

	otherActor = originator->ent->actor;
	if ( otherActor )
	{
		iEnemy = originator->enemy - level.sentients;
		if ( self->sentientInfo[iEnemy].lastKnownPosTime < otherActor->sentientInfo[iEnemy].lastKnownPosTime )
		{
			SentientInfo_Copy(&self->sentientInfo[iEnemy], &otherActor->sentientInfo[iEnemy]);
		}
	}
	else
	{
		Actor_UpdateLastKnownPos(self, originator->enemy);
	}
}

static void __fastcall Actor_EventPain( actor_t *self, sentient_t *pCasualty, sentient_t *pAttacker )
{
	Actor_WasAttackedBy(self, pAttacker);
	Actor_UpdateLastKnownPos(self, pAttacker);
}

static void Actor_EventDeath( actor_t *self, sentient_t *pCasualty, sentient_t *pAttacker )
{
	Actor_UpdateLastKnownPos(self, pAttacker);
}

static void Actor_EventGrenadePing( actor_t *self, gentity_t *originator )
{
	Actor_GrenadePing(self, originator);
}

static void Actor_EventGunshot( actor_t *self, sentient_t *originator )
{
	Actor_UpdateLastKnownPos(self, originator);
}

// Empty and unused; original name unknown.
void Actor_EventStub()
{
}

static void __fastcall Actor_EventBullet( actor_t *self, gentity_t *originator, const float *vStart, const float *vEnd, qboolean bNoSuppression )
{
	if ( originator->sentient )
	{
		Actor_WasAttackedBy(self, originator->sentient);
		Actor_UpdateLastKnownPos(self, originator->sentient);
		if ( !bNoSuppression )
		{
			Actor_AddSuppressionLine(self, originator->sentient, vStart, vEnd);
		}
	}
}

void __fastcall Actor_ReceivePointEvent( actor_t *self, gentity_t *originator, ai_event_t eType, const float *vOrigin, float fDistSqrd, float fRadiusSqrd )
{
	sentient_t *pSentient;

	switch ( eType )
	{
	case AI_EV_FOOTSTEP:
	case AI_EV_FOOTSTEP_LITE:
		pSentient = originator->sentient;
		if ( !Actor_CaresAboutInfo(self, pSentient) )
		{
			return;
		}
		if ( Actor_IsUsingTurret(self) && turret_IsFiring(self->pTurret) )
		{
			if ( pSentient && level.time - self->sentientInfo[pSentient - level.sentients].lastKnownPosTime >= 3000 )
			{
				return;
			}
		}
		Actor_EventFootstep(self, pSentient);
		break;
	case AI_EV_NEW_ENEMY:
		Actor_EventNewEnemy(self, originator->sentient);
		break;
	case AI_EV_PAIN:
		if ( originator->sentient->attacker->sentient && Actor_CaresAboutInfo(self, originator->sentient->attacker->sentient) )
		{
			Actor_EventPain(self, originator->sentient, originator->sentient->attacker->sentient);
		}
		break;
	case AI_EV_DEATH:
		if ( originator->sentient->attacker->sentient && Actor_CaresAboutInfo(self, originator->sentient->attacker->sentient) )
		{
			Actor_EventDeath(self, originator->sentient, originator->sentient->attacker->sentient);
		}
		break;
	case AI_EV_GRENADE_COOK:
		Com_Printf("AI_EV_GRENADE_COOK not yet handled\n");
		break;
	case AI_EV_GRENADE_PING:
		Actor_EventGrenadePing(self, originator);
		break;
	case AI_EV_PROJECTILE_PING:
		Actor_EventGrenadePing(self, originator);
		break;
	case AI_EV_GUNSHOT:
		pSentient = originator->sentient;
		if ( Actor_CaresAboutInfo(self, pSentient) )
		{
			Actor_EventGunshot(self, pSentient);
		}
		break;
	case AI_EV_DOOR_OPEN:
		Com_Printf("AI_EV_DOOR_OPEN not yet handled\n");
		break;
	case AI_EV_DOOR_KICK:
		Com_Printf("AI_EV_DOOR_KICK not yet handled\n");
		break;
	default:
		break;
	}
}

void __fastcall Actor_ReceiveLineEvent( actor_t *self, gentity_t *originator, ai_event_t eType, const float *vStart, const float *vEnd, const float *vClosest, float fDistSqrd, float fRadiusSqrd )
{
	switch ( eType )
	{
	case AI_EV_BULLET:
		Actor_EventBullet(self, originator, vStart, vEnd, qfalse);
		break;

	case AI_EV_PROJECTILE_IMPACT:
		Actor_EventBullet(self, originator, vStart, vEnd, qtrue);
		break;

	default:
		break;
	}
}

void __fastcall Actor_ReceiveArcEvent( actor_t *self, gentity_t *originator, ai_event_t eventType, const float *origin, float dist, float radius, float angle0, float angle1, float halfHeight )
{
	if ( eventType == AI_EV_BADPLACE_ARC )
	{
		Actor_Badplace_Ping(self);
	}
}
