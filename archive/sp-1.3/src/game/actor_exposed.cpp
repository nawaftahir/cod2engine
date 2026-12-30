#include "g_local.h"

static const float REACQUIRE_PATH_DIST = 192.0f;

static void Actor_Exposed_CheckLockGoal( actor_t *self )
{
	float diff;

	if ( self->useEnemyGoal || self->eAnimMode == AI_ANIM_MOVE_CODE || level.time < self->mayMoveTime + 1000 )
	{
		return;
	}

	if ( Actor_KeepClaimedNode( self ) )
	{
		return;
	}

	diff = self->codeGoal.radius - 30.0f;

	if ( diff > 0.0f && Vec2DistanceSq( self->ent->r.currentOrigin, self->codeGoal.pos ) < diff * diff )
	{
		return;
	}

	self->moveMode = 0;
	self->eAnimMode = AI_ANIM_MOVE_CODE;
}

static void Actor_Exposed_Combat( actor_t *self )
{
	scr_animscript_t *pAttackScriptFunc;
	pathnode_t *pNode;
	sentient_info_t *pInfo;

	Actor_AnimCombat( self );

	if ( Actor_IsAtGoal( self ) )
	{
		Actor_Exposed_CheckLockGoal( self );
		pInfo = &self->sentientInfo[self->sentient->enemy - level.sentients];

		if ( !pInfo->VisCache.iLastVisTime || level.time - pInfo->VisCache.iLastVisTime >= 5000 )
		{
			pNode = self->sentient->pClaimedNode;

			if ( pNode && Path_IsValidClaimNode( pNode )
				&& ( !Actor_Cover_PickAttackScript( self, pNode, qtrue, &pAttackScriptFunc ) || pAttackScriptFunc ) )
			{
				Actor_SetOrientMode( self, AI_ORIENT_TO_GOAL );
				return;
			}
		}
	}

	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY );
}

bool __fastcall Actor_Exposed_Start( actor_t *self, ai_state_t ePrevState )
{
	Actor_SetSubState( self, STATE_EXPOSED_COMBAT );
	return true;
}

void __fastcall Actor_Exposed_Finish( actor_t *self, ai_state_t eNextState )
{
}

void Actor_Exposed_Suspend( actor_t *self, ai_state_t eNextState )
{
}

bool __fastcall Actor_Exposed_Resume( actor_t *self, ai_state_t ePrevState )
{
	Actor_SetSubState( self, STATE_EXPOSED_COMBAT );
	return true;
}

static void Actor_Exposed_DecideSubState( actor_t *self )
{
	if ( !self->sentient->enemy )
	{
		Actor_SetSubState( self, STATE_EXPOSED_NONCOMBAT );
		return;
	}

	switch ( self->eSubState )
	{
	case STATE_EXPOSED_NONCOMBAT:
		if ( Actor_CanSeeEnemy( self ) )
		{
			Actor_SetSubState( self, STATE_EXPOSED_COMBAT );
		}
		break;

	case STATE_EXPOSED_REACQUIRE_MOVE:
		if ( !Actor_HasPath( self ) || self->pPileUpActor || self->pCloseEnt )
		{
			Actor_SetSubState( self, STATE_EXPOSED_COMBAT );
		}
		else if ( Actor_CanSeeEnemy( self ) && Actor_CanShootEnemy( self ) )
		{
			Actor_SetSubState( self, STATE_EXPOSED_COMBAT );
		}
		break;
	}
}

void Actor_Exposed_FindReacquireNode( actor_t *self )
{
	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		self->iPotentialReacquireNodeCount = 0;
		return;
	}

	self->iPotentialReacquireNodeCount = Actor_Cover_FindBestCoverList( self, NULL, NULL, NULL,
		self->pPotentialReacquireNode, ARRAY_COUNT( self->pPotentialReacquireNode ) );
}

pathnode_t *Actor_Exposed_GetReacquireNode( actor_t *self )
{
	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		self->iPotentialReacquireNodeCount = 0;
		return NULL;
	}

	if ( !self->iPotentialReacquireNodeCount )
	{
		return NULL;
	}

	if ( !Actor_HasPath( self ) && level.time < self->iTeamMoveWaitTime )
	{
		self->iPotentialReacquireNodeCount = 0;
		return NULL;
	}

	self->iPotentialReacquireNodeCount--;
	return self->pPotentialReacquireNode[self->iPotentialReacquireNodeCount];
}

bool Actor_Exposed_UseReacquireNode( actor_t *self, pathnode_t *pNode )
{
	vec3_t vFrom;
	vec3_t vPoint;

	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		return false;
	}

	if ( !Path_CanClaimNode( pNode, self->sentient ) )
	{
		return false;
	}

	VectorCopy( pNode->constant.vOrigin, vFrom );
	vFrom[2] += ACTOR_EYE_OFFSET;
	Sentient_GetEyePosition( self->sentient->enemy, vPoint );

	if ( !Actor_CanSeePointFrom( self, vFrom, vPoint, 0.0f, self->sentient->enemy->ent->s.number ) )
	{
		return false;
	}

	if ( !Actor_FindPathToNode( self, pNode, qtrue ) )
	{
		return false;
	}

	Sentient_ClaimNode( self->sentient, pNode );
	self->iPotentialReacquireNodeCount = 0;
	Actor_SetSubState( self, STATE_EXPOSED_REACQUIRE_MOVE );
	return true;
}

bool __fastcall Actor_Exposed_ReacquireStep( actor_t *self, float fDist )
{
	static const float fSign[2] = { -1.0f, 1.0f };
	int iOrder = 0;
	int i = 0;
	vec3_t vEnemyPos;
	vec3_t vStepDir;
	vec3_t vEyePos;
	vec3_t vStartPos;
	vec3_t vCheckPos;
	vec3_t vTraceEndPos;
	vec3_t vMovePos;
	vec3_t forward;
	float fYaw;
	float fScale = 0.0f;
	float stepheight;
	sentient_t *enemy;

	enemy = self->sentient->enemy;

	if ( !enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		return false;
	}

	fYaw = self->fDesiredBodyYaw + 90.0f;
	Sentient_GetEyePosition( enemy, vEnemyPos );
	YawVectors( fYaw, vStepDir, NULL );
	Sentient_GetOrigin( self->sentient->enemy, forward );
	VectorSubtract( forward, self->ent->r.currentOrigin, forward );

	if ( forward[0] * forward[0] + forward[1] * forward[1] <= 1.0f )
	{
		return false;
	}

	Vec2Normalize( forward );
	forward[2] = 0.0f;
	VectorSet( vStepDir, forward[1], -forward[0], 0.0f );
	Actor_GetEyePosition( self, vEyePos );
	VectorCopy( self->ent->r.currentOrigin, vStartPos );
	iOrder = G_rand() & 1;

	for ( i = 0; i < 2; i++ )
	{
		fScale = fSign[i ^ iOrder] * fDist;
		VectorMA2( vEyePos, fScale, vStepDir, vCheckPos );
		vCheckPos[2] = vEyePos[2];

		if ( ai_debugCoverEntityNum->current.integer == self->ent->s.number )
		{
			vec4_t color;

			color[0] = color[1] = color[2] = color[3] = 1.0f;

			G_DebugLine( vCheckPos, vEnemyPos, color, qfalse, 30 );
			G_DebugLine( vCheckPos, self->sentient->enemy->ent->r.currentOrigin, colorRed, qfalse, 30 );
			G_DebugLine( vCheckPos, self->ent->r.currentOrigin, colorBlue, qfalse, 30 );
		}

		if ( !Actor_CanSeePointFrom( self, vCheckPos, vEnemyPos, self->fMaxSightDistSqrd, enemy->ent->s.number ) )
		{
			continue;
		}

		VectorMA2( vStartPos, fScale, vStepDir, vMovePos );
		vMovePos[2] = vStartPos[2];
		stepheight = self->Physics.prone ? 10.0f : 18.0f;

		if ( !Path_PredictionTrace( vStartPos, vMovePos, ENTITYNUM_NONE, self->Physics.iTraceMask | CONTENTS_NONCOLLIDING, vTraceEndPos, stepheight ) )
		{
			continue;
		}

		if ( !Actor_PointAtGoal( vTraceEndPos, &self->codeGoal ) )
		{
			continue;
		}

		Actor_FindPath( self, vTraceEndPos, qfalse );

		if ( Actor_HasPath( self ) )
		{
			Actor_SetSubState( self, STATE_EXPOSED_REACQUIRE_MOVE );
			Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY );
			return true;
		}
	}

	return false;
}

void Actor_Exposed_FindReacquireDirectPath( actor_t *self )
{
	vec3_t vEnemyPos;

	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		Actor_ClearPath( self );
		return;
	}

	Sentient_GetOrigin( self->sentient->enemy, vEnemyPos );
	Actor_FindPathToSentient( self, self->sentient->enemy, qtrue );

	if ( !Actor_PointAtGoal( vEnemyPos, &self->codeGoal ) )
	{
		Actor_ClipPathToGoal( self );
	}

	Actor_BeginTrimPath( self );
}

void Actor_Exposed_FindReacquireProximatePath( actor_t *self )
{
	vec3_t vEnemyPos;

	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		Actor_ClearPath( self );
		return;
	}

	float fDistSqrd;
	float fMaxDistSqrd;

	Sentient_GetOrigin( self->sentient->enemy, vEnemyPos );
	fDistSqrd = Vec3DistanceSq( self->ent->r.currentOrigin, vEnemyPos ) * 0.25f;
	fMaxDistSqrd = self->fMaxSightDistSqrd * 0.0625f;
	if ( fDistSqrd > fMaxDistSqrd )
	{
		fDistSqrd = fMaxDistSqrd;
	}
	Actor_FindPathInGoalNear( self, vEnemyPos, fDistSqrd );
	Actor_BeginTrimPath( self );
}

bool Actor_Exposed_ReacquireMove( actor_t *self )
{
	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		return false;
	}

	if ( !Actor_HasPath( self ) )
	{
		return false;
	}

	Actor_SetSubState( self, STATE_EXPOSED_REACQUIRE_MOVE );
	return true;
}

static void Actor_Exposed_Reacquire_Move( actor_t *self )
{
	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION_SIDESTEP );
	Actor_MoveAlongPathWithTeam( self, qtrue, qfalse, qtrue );
}

static void Actor_Exposed_MoveToGoal_Move( actor_t *self )
{
	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION );
	Actor_MoveAlongPathWithTeam( self, qtrue, qtrue, qtrue );
}

bool Actor_Exposed_IsShortMove( actor_t *self )
{
	if ( !Actor_HasPath( self ) || level.time - self->Path.iPathTime >= 2000 )
	{
		return false;
	}

	return !Path_DistanceGreaterThan( &self->Path, REACQUIRE_PATH_DIST );
}

static void Actor_Exposed_NonCombat_Think( actor_t *self )
{
	ai_orient_mode_t orientMode;
	pathnode_t *node;

	node = self->sentient->pClaimedNode;
	Actor_FindPathToGoal( self );

	if ( Actor_HasPath( self ) )
	{
		bool bRun = true;
		vec3_t vDelta;

		self->pszDebugInfo = "noncombat_move";
		VectorSubtract( self->ent->r.currentOrigin, self->Path.vFinalGoal, vDelta );
		if ( !( Vec3LengthSq( vDelta ) >= self->fWalkDist * self->fWalkDist ) )
		{
			bRun = false;
		}
		Actor_MoveAlongPathWithTeam( self, bRun, qtrue, qtrue );

		if ( Actor_Exposed_IsShortMove( self ) && node && Path_IsValidClaimNode( node ) )
		{
			orientMode = AI_ORIENT_TO_GOAL;
		}
		else
		{
			orientMode = AI_ORIENT_TO_MOTION;
		}

		if ( ai_moveOrientMode->current.integer )
		{
			orientMode = (ai_orient_mode_t)ai_moveOrientMode->current.integer;
		}

		if ( !Actor_IsAtGoal( self ) )
		{
			Actor_SetOrientMode( self, orientMode );
		}
		else if ( self->sentient->pClaimedNode && Path_IsValidClaimNode( self->sentient->pClaimedNode ) )
		{
			Actor_SetOrientMode( self, orientMode );
		}
		else
		{
			Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION );
		}
	}
	else
	{
		self->pszDebugInfo = "noncombat_stop";

		if ( !Actor_IsAtGoal( self ) )
		{
			if ( self->sentient->enemy )
			{
				Actor_AnimCombat( self );
			}
			else
			{
				Actor_AnimStop( self, Actor_GetStopAnim( self ) );
			}

			Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY );
			return;
		}

		if ( self->sentient->pClaimedNode && Path_IsValidClaimNode( self->sentient->pClaimedNode ) )
		{
			Actor_AnimStop( self, Actor_GetStopAnim( self ) );
			Actor_SetOrientMode( self, AI_ORIENT_TO_GOAL );
			return;
		}

		Actor_Exposed_CheckLockGoal( self );

		if ( self->sentient->enemy )
		{
			Actor_AnimCombat( self );
		}
		else
		{
			Actor_AnimStop( self, Actor_GetStopAnim( self ) );
		}

		Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY );
	}
}

actor_think_result_t __fastcall Actor_Exposed_Think( actor_t *self )
{
	self->pszDebugInfo = "exposed";

	if ( self->pGrenade )
	{
		Actor_SetState( self, AIS_GRENADE_RESPONSE );
		return ACTOR_THINK_REPEAT;
	}

	if ( self->isInBadPlace )
	{
		Actor_SetState( self, AIS_BADPLACE_FLEE );
		return ACTOR_THINK_REPEAT;
	}

	if ( self->pTurret )
	{
		if ( !self->pTurret->active )
		{
			Actor_SetState( self, AIS_TURRET );
			return ACTOR_THINK_REPEAT;
		}

		self->pTurret = NULL;
	}

	Actor_PreThink( self );
	Actor_Exposed_DecideSubState( self );

	switch ( self->eSubState )
	{
	case STATE_EXPOSED_COMBAT:
		self->pszDebugInfo = "exposed_combat";
		Actor_FindPathToGoal( self );

		if ( Actor_HasPath( self ) && Actor_CanSeeEnemy( self )
			&& ( self->pPileUpActor || self->pCloseEnt || Actor_IsAtGoal( self ) ) )
		{
			Actor_ClearPath( self );
		}

		if ( !Actor_HasPath( self ) )
		{
			Actor_Exposed_Combat( self );
		}
		else
		{
			Actor_Exposed_MoveToGoal_Move( self );
		}
		break;

	case STATE_EXPOSED_NONCOMBAT:
		Actor_Exposed_NonCombat_Think( self );
		break;

	case STATE_EXPOSED_REACQUIRE_MOVE:
		self->pszDebugInfo = "exposed_reacquire_move";
		Actor_Exposed_Reacquire_Move( self );
		break;
	}

	Actor_PostThink( self );
	return ACTOR_THINK_DONE;
}

void __fastcall Actor_Exposed_Touch( actor_t *self, gentity_t *pOther )
{
	if ( pOther->sentient )
	{
		Actor_GetPerfectInfo( self, pOther->sentient );
	}
}
