#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../server/server.h"

#define MASK_SIGHT 0x280d803
#define MASK_CAN_SHOOT 0x200c861

static const float SIGHT_MIN_VISIBILITY = 0.2f;
static const float LAST_KNOWN_POS_DIST = 512.0f;

struct sentient_sort_t
{
	sentient_t *sentient;
	float fMetric;
};

static bool __fastcall Actor_SightTrace( actor_t *self, const float *vStart, const float *vEnd, int ignoreEntityNum )
{
	int hitNum;

	self->iTraceCount++;
	SV_SightTrace(&hitNum, vStart, vec3_origin, vec3_origin, vEnd, self->ent->s.number, ignoreEntityNum, MASK_SIGHT);
	if ( hitNum )
	{
		return false;
	}
	if ( SV_FX_GetVisibility(vStart, vEnd) < SIGHT_MIN_VISIBILITY )
	{
		return false;
	}
	return true;
}

bool __fastcall Actor_CanSeePointFrom( actor_t *self, const float *vStart, const float *vEnd, float fMaxDistSqrd, int ignoreEntityNum )
{
	float fDistSqrd;

	if ( fMaxDistSqrd != 0.0f )
	{
		vec3_t vDelta;
		VectorSubtract(vEnd, vStart, vDelta);
		fDistSqrd = Vec3LengthSq(vDelta);
		if ( fDistSqrd > fMaxDistSqrd || fDistSqrd > level.fFogOpaqueDistSqrd )
		{
			return false;
		}
	}

	return Actor_SightTrace(self, vStart, vEnd, ignoreEntityNum);
}

static qboolean __fastcall PointInFovAndRange( actor_t *self, const float *vStart, const float *vEnd, float fovDot, float fMaxDistSqrd )
{
	vec3_t vDelta;
	vec3_t vForward;
	float fDistSqrd;
	float fDot;

	VectorSubtract(vEnd, vStart, vDelta);
	fDistSqrd = Vec3LengthSq(vDelta);

	if ( fMaxDistSqrd != 0.0f && ( fDistSqrd > fMaxDistSqrd || fDistSqrd > level.fFogOpaqueDistSqrd ) )
	{
		return qfalse;
	}

	if ( fovDot == 0.0f )
	{
		return qtrue;
	}

	Actor_GetEyeDirection(self, vForward);
	fDot = DotProduct(vDelta, vForward);
	if ( fDot < 0.0f || fDot * fDot < fDistSqrd * fovDot * fovDot )
	{
		return qfalse;
	}

	return qtrue;
}

bool __fastcall Actor_CanSeePoint( actor_t *self, const float *vPoint )
{
	return Actor_CanSeePointEx(self, vPoint, self->fovDot, self->fMaxSightDistSqrd, ENTITYNUM_NONE);
}

bool __fastcall Actor_CanSeeEntityPoint( actor_t *self, const float *vPoint, const gentity_t *ent )
{
	return Actor_CanSeePointEx(self, vPoint, self->fovDot, self->fMaxSightDistSqrd, ent->s.number);
}

static bool __fastcall Actor_CanSeePointExInternal( actor_t *self, const float *vPoint, float fovDot, float fMaxDistSqrd, int ignoreEntityNum, const float *vViewPos )
{
	if ( !PointInFovAndRange(self, vViewPos, vPoint, fovDot, fMaxDistSqrd) )
	{
		return false;
	}

	return Actor_SightTrace(self, vViewPos, vPoint, ignoreEntityNum);
}

bool __fastcall Actor_CanSeePointEx( actor_t *self, const float *vPoint, float fovDot, float fMaxDistSqrd, int ignoreEntityNum )
{
	vec3_t vViewPos;
	vec2_t localAngles;

	if ( !Actor_IsUsingTurret(self) || !turret_CanTargetPoint(self->pTurret, vPoint, vViewPos, localAngles) )
	{
		Actor_GetEyePosition(self, vViewPos);
	}

	return Actor_CanSeePointExInternal(self, vPoint, fovDot, fMaxDistSqrd, ignoreEntityNum, vViewPos);
}

bool __fastcall Actor_CanSeeEntity( actor_t *self, const gentity_t *ent )
{
	return Actor_CanSeeEntityEx(self, ent, self->fovDot, self->fMaxSightDistSqrd);
}

bool __fastcall Actor_CanSeeEntityEx( actor_t *self, const gentity_t *ent, float fovDot, float fMaxDistSqrd )
{
	vec3_t vDestPos;
	vec3_t vViewPos;
	vec2_t localAngles;
	sentient_t *sentient;
	sentient_info_t *pInfo;
	bool bVisible;
	bool bOtherVisible;
	float fovDotUse;

	sentient = ent->sentient;

	if ( sentient )
	{
		pInfo = &self->sentientInfo[sentient - level.sentients];
		Sentient_GetEyePosition(sentient, vDestPos);

		if ( !Actor_IsUsingTurret(self) )
		{
			Actor_GetEyePosition(self, vViewPos);
		}
		else if ( !turret_CanTargetPoint(self->pTurret, vDestPos, vViewPos, localAngles)
		       && !turret_CanTargetSentient(self->pTurret, sentient, vDestPos, vViewPos, localAngles) )
		{
			if ( level.time - pInfo->lastKnownPosTime >= 1000 && Vec2DistanceSq(vDestPos, self->ent->r.currentOrigin) >= Square(LAST_KNOWN_POS_DIST) )
			{
				return false;
			}
			Actor_GetEyePosition(self, vViewPos);
		}

		fovDotUse = fovDot;
		if ( self->sentient->enemy == sentient || self->pFavoriteEnemy == sentient )
		{
			fovDotUse = 0.0f;
		}

		bVisible = Actor_CanSeePointExInternal(self, vDestPos, fovDotUse, fMaxDistSqrd, ent->s.number, vViewPos);
	}
	else
	{
		pInfo = NULL;
		VectorAdd(ent->r.mins, ent->r.maxs, vDestPos);
		VectorScale(vDestPos, 0.5f, vDestPos);
		bVisible = Actor_CanSeePointEx(self, vDestPos, fovDot, fMaxDistSqrd, ent->s.number);
	}

	// seen with stricter limits or missed with looser ones: also true for the actor's own limits
	if ( bVisible ? (fovDot >= self->fovDot && fMaxDistSqrd <= self->fMaxSightDistSqrd)
	              : (fovDot <= self->fovDot && fMaxDistSqrd >= self->fMaxSightDistSqrd) )
	{
		if ( sentient )
		{
			VisCache_Update(&pInfo->VisCache, bVisible);
			if ( bVisible )
			{
				if ( !Actor_IsUsingTurret(self) )
				{
					pInfo->attackTime = 0;
				}
				Actor_UpdateLastKnownPos(self, sentient);
			}
		}
	}

	if ( !bVisible )
	{
		return false;
	}

	if ( ent->actor && !Actor_IsUsingTurret(self) && !Actor_IsUsingTurret(ent->actor) )
	{
		bOtherVisible = true;
		if ( !PointInFovAndRange(ent->actor, vDestPos, vViewPos, ent->actor->fovDot, ent->actor->fMaxSightDistSqrd) )
		{
			bOtherVisible = false;
		}

		pInfo = &ent->actor->sentientInfo[self->sentient - level.sentients];
		VisCache_Update(&pInfo->VisCache, bOtherVisible);
		if ( bOtherVisible )
		{
			pInfo->attackTime = 0;
			Actor_UpdateLastKnownPos(ent->actor, self->sentient);
		}
	}

	return true;
}

bool __fastcall Actor_CanSeeSentient( actor_t *self, sentient_t *sentient, int iMaxLatency )
{
	sentient_info_t *pInfo;

	pInfo = &self->sentientInfo[sentient - level.sentients];
	if ( pInfo->VisCache.iLastUpdateTime && pInfo->VisCache.iLastUpdateTime + iMaxLatency >= level.time )
	{
		return pInfo->VisCache.bVisible;
	}
	return Actor_CanSeeEntity(self, sentient->ent);
}

bool __fastcall Actor_CanSeeEnemy( actor_t *self )
{
	return Actor_CanSeeSentient(self, self->sentient->enemy, 250);
}

bool __fastcall Actor_CanSeeSentientEx( actor_t *self, sentient_t *sentient, float fovDot, float fMaxDistSqrd, int iMaxLatency )
{
	sentient_info_t *pInfo;

	pInfo = &self->sentientInfo[sentient - level.sentients];
	if ( pInfo->VisCache.iLastUpdateTime && pInfo->VisCache.iLastUpdateTime + iMaxLatency >= level.time
	  && pInfo->VisCache.bVisible && fovDot <= self->fovDot && fMaxDistSqrd <= self->fMaxSightDistSqrd )
	{
		return true;
	}
	return Actor_CanSeeEntityEx(self, sentient->ent, fovDot, fMaxDistSqrd);
}

// Original name unknown.
bool __fastcall Actor_CanSeeEnemyEx( actor_t *self, float fovDot, float fMaxDistSqrd, int iMaxLatency )
{
	sentient_t *enemy;

	enemy = self->sentient->enemy;
	if ( !enemy )
	{
		return false;
	}
	return Actor_CanSeeSentientEx(self, enemy, fovDot, fMaxDistSqrd, iMaxLatency);
}

bool __fastcall Actor_CanShootFrom( actor_t *self, const float *vTarget, const float *vFrom )
{
	trace_t results;
	sentient_t *pHitSentient;
	vec3_t vDelta;

	VectorSubtract(vFrom, vTarget, vDelta);
	if ( Vec3LengthSq(vDelta) > level.fFogOpaqueDistSqrd )
	{
		return false;
	}

	G_TraceCapsule(&results, vFrom, vec3_origin, vec3_origin, vTarget, self->ent->s.number, MASK_CAN_SHOOT);
	if ( results.fraction == 1.0f )
	{
		return true;
	}

	pHitSentient = g_entities[results.entityNum].sentient;
	return pHitSentient && pHitSentient->eTeam != self->sentient->eTeam;
}

bool __fastcall Actor_CanShootEnemy( actor_t *self )
{
	vec3_t vTarget;
	vec3_t vMuzzle;

	Sentient_GetEyePosition(self->sentient->enemy, vTarget);
	vTarget[2] -= 16.0f;
	if ( !Actor_GetMuzzleInfo(self, vMuzzle, NULL) )
	{
		return false;
	}

	return Actor_CanShootFrom(self, vTarget, vMuzzle);
}

static int compare_sentient_sort( const void *pe1, const void *pe2 )
{
	return *(const int *)((const char *)pe2 + 4) - *(const int *)((const char *)pe1 + 4);
}

void __fastcall Actor_UpdateSight( actor_t *self )
{
	team_t enemyTeam;
	int iTeamFlags;
	sentient_t *sentient;
	sentient_sort_t check[33];
	int iCheckCount;
	int i;
	int iOldTraceCount;
	vec3_t v;
	float fDistSqrd;

	enemyTeam = Sentient_EnemyTeam(self->sentient->eTeam);
	if ( enemyTeam == TEAM_FREE )
	{
		return;
	}

	iTeamFlags = 1 << enemyTeam;
	iCheckCount = 0;

	for ( sentient = Sentient_FirstSentient(iTeamFlags); sentient; sentient = Sentient_NextSentient(sentient, iTeamFlags) )
	{
		Sentient_GetOrigin(sentient, v);
		VectorSubtract(v, self->ent->r.currentOrigin, v);
		fDistSqrd = v[1] * v[1] + v[0] * v[0] + v[2] * v[2];
		if ( fDistSqrd != 0.0f )
		{
			int age = level.time - self->sentientInfo[sentient - level.sentients].VisCache.iLastUpdateTime - 100;

			check[iCheckCount].sentient = sentient;
			check[iCheckCount].fMetric = I_rsqrt(fDistSqrd) * I_ClampNonNegative(age);
			iCheckCount++;
		}
	}

	if ( iCheckCount > 1 )
	{
		qsort(check, iCheckCount, sizeof(sentient_sort_t), compare_sentient_sort);
	}

	iOldTraceCount = self->iTraceCount;
	for ( i = 0; i < iCheckCount; i++ )
	{
		sentient = check[i].sentient;
		sentient_info_t *pInfo = &self->sentientInfo[sentient - level.sentients];
		if ( !pInfo->VisCache.iLastUpdateTime || pInfo->VisCache.iLastUpdateTime < level.time )
		{
			Actor_CanSeeEntityEx(self, sentient->ent, self->fovDot, self->fMaxSightDistSqrd);
		}
		if ( self->iTraceCount != iOldTraceCount )
		{
			break;
		}
	}
}
