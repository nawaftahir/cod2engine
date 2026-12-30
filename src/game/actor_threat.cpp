#include "../qcommon/qcommon.h"
#include "g_local.h"

static const float THREAT_CLOSE_DIST_SQRD = 4096.0f;
static const float AI_THREAT_DISTANCE_RATE = 0.00125f;

static void __fastcall Actor_PotentialThreat_Debug( actor_t *self );

void __fastcall Actor_FlagEnemyUnattackable( actor_t *self )
{
	sentient_t *enemy;

	enemy = self->sentient->enemy;
	if ( enemy && self->eState[self->iSimulatedStateLevel] == AIS_EXPOSED )
	{
		self->sentientInfo[enemy - level.sentients].attackTime = 0x7fffffff;
		Actor_SetSubState(self, STATE_EXPOSED_NONCOMBAT);
	}
}

qboolean __fastcall Actor_CaresAboutInfo( actor_t *self, sentient_t *pOther )
{
	int lastKnownPosTime;
	int *pTime = &lastKnownPosTime;

	*pTime = self->sentientInfo[pOther - level.sentients].lastKnownPosTime;
	if ( lastKnownPosTime <= 0 || level.time - lastKnownPosTime >= 2000 )
	{
		return qtrue;
	}
	return qfalse;
}

static int __fastcall Actor_ThreatFromScariness( float fScariness )
{
	int threat = (int)(fScariness * -100.0f);
	if ( threat < -500 )
	{
		return -500;
	}
	if ( threat > 1000 )
	{
		return 1000;
	}
	return threat;
}

static int __fastcall Actor_ThreatFromDistance( float fDistance )
{
	if ( fDistance >= 2000.0f )
	{
		return 0;
	}
	return I_fround((2000.0f - fDistance) * (2000.0f - fDistance) * AI_THREAT_DISTANCE_RATE);
}

static int __fastcall Actor_UpdateSingleThreat( actor_t *self, sentient_t *enemy )
{
	sentient_info_t *pInfo;
	int threat;
	qboolean isVisible;
	qboolean isFullyAware;
	qboolean friendlyTimingOut;
	float fDistance;
	float fScariness;
	int scarinessThreat;
	int distThreat;
	int effectiveAttackerCount;
	int attackerScore;
	int enemyBonus;

	pInfo = &self->sentientInfo[enemy - level.sentients];
	friendlyTimingOut = qfalse;

	if ( self->bPacifist && (!pInfo->iLastAttackMeTime || level.time - pInfo->iLastAttackMeTime >= self->iPacifistWait) )
	{
		return -0x7fffffff - 1;
	}

	fDistance = Vec3Distance(self->ent->r.currentOrigin, pInfo->vLastKnownPos);
	isVisible = pInfo->VisCache.bVisible;
	isFullyAware = isVisible;

	if ( !isFullyAware )
	{
		if ( enemy == self->sentient->enemy )
		{
			vec3_t enemyPos;
			vec3_t vDelta;

			Sentient_GetOrigin(enemy, enemyPos);
			VectorSubtract(pInfo->vLastKnownPos, enemyPos, vDelta);
			if ( Vec3LengthSq(vDelta) < THREAT_CLOSE_DIST_SQRD )
			{
				pathnode_t *myNode = Sentient_NearestNode(self->sentient);
				pathnode_t *enemyNode = Sentient_NearestNode(enemy);

				if ( myNode && enemyNode && Path_NodesVisible(myNode, enemyNode) )
				{
					isFullyAware = qtrue;
				}
				else
				{
					friendlyTimingOut = (level.time - pInfo->lastKnownPosTime < 10000);
				}
			}
			else
			{
				friendlyTimingOut = (level.time - pInfo->lastKnownPosTime < 10000);
			}
		}
		else
		{
			isFullyAware = (level.time - pInfo->lastKnownPosTime < 5000);
		}
	}

	if ( isFullyAware || friendlyTimingOut )
	{
		fScariness = Sentient_GetScarinessForDistance(self->sentient, enemy, fDistance);
		fScariness -= Sentient_GetScarinessForDistance(enemy, self->sentient, fDistance);
	}
	else
	{
		fScariness = 0.0f;
	}

	threat = enemy->iThreatBias;
	if ( isVisible )
	{
		threat += 1000;
	}
	else if ( isFullyAware )
	{
		threat += 500;
	}
	else if ( friendlyTimingOut )
	{
		threat += 250;
	}

	scarinessThreat = Actor_ThreatFromScariness(fScariness);
	distThreat = Actor_ThreatFromDistance(fDistance);
	threat += scarinessThreat + distThreat;

	effectiveAttackerCount = enemy == self->sentient->enemy ? enemy->iAttackerCount - 1 : enemy->iAttackerCount;
	attackerScore = I_max(effectiveAttackerCount * -100, -400);
	threat += attackerScore;

	enemyBonus = 0;
	if ( enemy == self->sentient->enemy )
	{
		if ( isFullyAware )
		{
			enemyBonus = 1000;
		}
		else
		{
			enemyBonus = friendlyTimingOut ? 500 : 100;
		}
	}

	threat += enemyBonus;

	if ( ai_debugThreat->current.integer == self->ent->s.number )
	{
		Com_DPrintf("%s ent %i, threat %i: dist %.0f, scary %.2f, atk %i posTime %i",
		            enemy == self->sentient->enemy ? "^1" : "^7",
		            enemy->ent->s.number,
		            threat,
		            fDistance,
		            fScariness,
		            effectiveAttackerCount,
		            pInfo->lastKnownPosTime);
		if ( isVisible )
		{
			Com_DPrintf(", vis");
		}
		else if ( isFullyAware )
		{
			Com_DPrintf(", aware");
		}
		else if ( friendlyTimingOut )
		{
			Com_DPrintf(", friendlyTimeOut");
		}
		if ( enemy == self->sentient->enemy )
		{
			Com_DPrintf(", cur");
		}
		Com_DPrintf("\n");
	}

	return threat;
}

void __fastcall Actor_UpdateThreat( actor_t *self )
{
	team_t enemyTeam;
	int iTeamFlags;
	sentient_t *enemy;
	sentient_info_t *pInfo;
	int threat;
	int iMaxThreat;
	sentient_t *pScariestEnemy;
	bool usingTurret;
	bool goodEnemyOnly;
	bool bGood;

	if ( ai_showPotentialThreatDir->current.enabled )
	{
		Actor_PotentialThreat_Debug(self);
	}

	enemyTeam = Sentient_EnemyTeam(self->sentient->eTeam);
	if ( enemyTeam == TEAM_FREE )
	{
		return;
	}

	iTeamFlags = 1 << enemyTeam;
	if ( ai_debugThreat->current.integer == self->ent->s.number )
	{
		Com_DPrintf("------------------------------------------------------------\n");
	}

	iMaxThreat = -0x7fffffff;
	pScariestEnemy = NULL;
	usingTurret = Actor_IsUsingTurret(self);
	goodEnemyOnly = usingTurret;

	for ( enemy = Sentient_FirstSentient(iTeamFlags); enemy; enemy = Sentient_NextSentient(enemy, iTeamFlags) )
	{
		pInfo = &self->sentientInfo[enemy - level.sentients];
		if ( pInfo->lastKnownPosTime <= 0 || (enemy->ent->flags & FL_NOTARGET) || enemy->bIgnoreMe )
		{
			continue;
		}

		if ( (usingTurret || (pInfo->VisCache.iLastVisTime && level.time - pInfo->VisCache.iLastVisTime < 5000))
		  && pInfo->attackTime <= level.time )
		{
			bGood = true;
		}
		else
		{
			bGood = false;
			if ( goodEnemyOnly )
			{
				continue;
			}
		}

		threat = Actor_UpdateSingleThreat(self, enemy);
		if ( threat == -0x7fffffff - 1 )
		{
			continue;
		}

		if ( iMaxThreat < threat || (!goodEnemyOnly && bGood) || enemy == self->pFavoriteEnemy )
		{
			iMaxThreat = (enemy == self->pFavoriteEnemy) ? 0x7ffffffe : threat;
			pScariestEnemy = enemy;
			goodEnemyOnly = bGood;
		}
	}

	Sentient_SetEnemy(self->sentient, pScariestEnemy, qtrue);
}

void __fastcall Actor_CanAttackAll( actor_t *self )
{
	team_t enemyTeam;
	int iTeamFlags;
	sentient_t *enemy;

	enemyTeam = Sentient_EnemyTeam(self->sentient->eTeam);
	if ( enemyTeam == TEAM_FREE )
	{
		return;
	}

	iTeamFlags = 1 << enemyTeam;
	for ( enemy = Sentient_FirstSentient(iTeamFlags); enemy; enemy = Sentient_NextSentient(enemy, iTeamFlags) )
	{
		self->sentientInfo[enemy - level.sentients].attackTime = 0;
	}
}

void __fastcall Actor_SetPotentialThreat( potential_threat_t *self, float yaw )
{
	float rad = yaw * (float)(3.14159265358979323846 / 180.0);
	self->isEnabled = true;
	self->direction[0] = cos(rad);
	self->direction[1] = sin(rad);
}

void __fastcall Actor_ClearPotentialThreat( potential_threat_t *self )
{
	self->isEnabled = false;
}

bool __fastcall Actor_GetPotentialThreat( potential_threat_t *self, float *potentialThreatDir )
{
	if ( self->isEnabled )
	{
		potentialThreatDir[0] = self->direction[0];
		potentialThreatDir[1] = self->direction[1];
	}
	return self->isEnabled;
}

static void __fastcall Actor_PotentialThreat_Debug( actor_t *self )
{
	vec3_t xyz;

	Sentient_GetDebugEyePosition(self->ent->sentient, xyz);
	if ( self->potentialThreat.isEnabled )
	{
		vec3_t end;

		end[0] = ( self->potentialThreat.direction[0] * 32.0f ) + xyz[0];
		end[1] = ( self->potentialThreat.direction[1] * 32.0f ) + xyz[1];
		end[2] = xyz[2];
		G_DebugLine(xyz, end, colorRed, qfalse, 0);
	}
	else
	{
		G_AddDebugString(xyz, colorWhite, 1.0f, "No Threat");
	}
}
