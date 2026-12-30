#include "g_local.h"

struct team_move_other_context_t
{
	sentient_t *other;
	vec3_t vOrgOther;
	vec2_t vVelOther;
	vec2_t vDelta;
	vec2_t vPerp;
	float fPosDeltaLengthSqrd;
	float fScale;
};

bool Actor_TeamMoveCheckWaitTimer( actor_t *self, ai_teammove_t *result )
{
	if ( level.time < self->iTeamMoveWaitTime )
	{
		*result = AI_TEAMMOVE_WAIT;
		return true;
	}
	if ( self->pCloseEnt )
	{
		self->iTeamMoveWaitTime = level.time + 50;
		*result = AI_TEAMMOVE_WAIT;
		return true;
	}
	return false;
}

static bool Actor_IsEnemy( actor_t *self, sentient_t *other )
{
	return !( ( 1 << other->eTeam ) & ~( 1 << Sentient_EnemyTeam( self->sentient->eTeam ) ) );
}

static void Actor_CalcInterval( actor_t *self, unsigned char bUseInterval, float *fIntervalSqrdOut, float *fWalkIntervalSqrdOut )
{
	float fInterval;
	float fWalkInterval;

	if ( bUseInterval )
	{
		fInterval = self->fInterval;
		fWalkInterval = fInterval * 0.5f;

		if ( fWalkInterval < 37.5f )
		{
			fWalkInterval = 37.5f;

			if ( fInterval < 30.0f )
			{
				fInterval = 30.0f;
			}
		}

		*fIntervalSqrdOut = fInterval * fInterval;
		*fWalkIntervalSqrdOut = fWalkInterval * fWalkInterval;
	}
	else
	{
		*fIntervalSqrdOut = 900.0f;
		*fWalkIntervalSqrdOut = 1406.25f;
	}
}

bool Actor_TeamMoveCalcMovementDir( team_move_context_t *context, ai_teammove_t *result )
{
	actor_t *self;
	float fVelSelf;

	self = context->self;
	Vector2Copy( self->Physics.vVelocity, context->vVelSelf );
	Vector2Copy( context->vVelSelf, context->vVelDirSelf );
	fVelSelf = Vec2Normalize( context->vVelDirSelf );

	if ( fVelSelf < 1.0f )
	{
		Vector2Copy( self->Path.lookaheadDir, context->vVelDirSelf );

		if ( context->vVelDirSelf[0] == 0.0f && context->vVelDirSelf[1] == 0.0f )
		{
			if ( !Path_UsesObstacleNegotiation( &self->Path ) )
			{
				Actor_ClearPath( self );
				*result = AI_TEAMMOVE_WAIT;
				return true;
			}

			*result = AI_TEAMMOVE_TRAVEL;
			return true;
		}

		Vec2Scale( context->vVelDirSelf, ACTOR_ASSUMED_PATH_SPEED, context->vVelSelf );
		fVelSelf = ACTOR_ASSUMED_PATH_SPEED;
	}

	context->fVelSelfSqrd = fVelSelf * fVelSelf;
	return false;
}

// Original name unknown.
qboolean Actor_TeamMoveHeightFar( const vec3_t vOrgSelf, const vec3_t vOrgOther )
{
	if ( I_fabs( vOrgSelf[2] - vOrgOther[2] ) >= 80.0f )
	{
		return qtrue;
	}

	return qfalse;
}

float Actor_TeamMoveDeltaCorrection( actor_t *self, float fVelSelfSqrd )
{
	if ( self->moveMode )
	{
		return fVelSelfSqrd * ( 0.1f * 0.1f );
	}

	return 0.0f;
}

void Actor_AddToList( int *dodgeEntities, int *dodgeEntityCount, int arraysz, actor_t *pOtherActor )
{
	dodgeEntities[*dodgeEntityCount] = pOtherActor->ent->s.number;
	( *dodgeEntityCount )++;
}

void Actor_TeamMoveSetDodge( team_move_context_t *context, team_move_other_context_t *context_other )
{
	context->fDodgePosDeltaLengthSqrd = context_other->fPosDeltaLengthSqrd;
	context->pDodgeOther = context_other->other;
}

static bool Actor_TeamMoveShouldTryDodgeSentient( team_move_context_t *context, team_move_other_context_t *context_other )
{
	actor_t *self;
	sentient_t *other;
	actor_t *pOtherActor;
	bool bOtherClose;
	bool otherIsMoving;
	bool bPileUpSelf;
	bool slowDown;
	bool selfIsMoving;

	self = context->self;
	other = context_other->other;
	pOtherActor = other->ent->actor;

	if ( pOtherActor )
	{
		if ( Actor_IsEnemy( self, other ) || other == self->sentient || pOtherActor->pPileUpEnt == self->ent )
		{
			return false;
		}
	}

	VectorCopy( other->ent->s.pos.trBase, context_other->vOrgOther );

	if ( Actor_TeamMoveHeightFar( context->vOrgSelf, context_other->vOrgOther ) )
	{
		return false;
	}

	context_other->vDelta[0] = context_other->vOrgOther[0] - context->vOrgSelf[0];
	context_other->vDelta[1] = context_other->vOrgOther[1] - context->vOrgSelf[1];
	context_other->fPosDeltaLengthSqrd = Vec2LengthSq( context_other->vDelta );

	if ( context_other->fPosDeltaLengthSqrd >= context->fMaxIntervalSqrd )
	{
		return false;
	}

	context_other->fScale = Dot2Product( context->vVelSelf, context_other->vDelta ) - context->fDeltaCorrection;

	if ( context_other->fScale <= 0.0f
		&& Dot2Product( self->Path.forwardLookaheadDir2D, context_other->vDelta ) <= 0.0f
		&& !context->bFailedLookahead )
	{
		return false;
	}

	bOtherClose = context_other->fPosDeltaLengthSqrd < 900.0f;
	selfIsMoving = Vec2LengthSq( self->Physics.vVelocity ) >= 1.0f;

	if ( pOtherActor )
	{
		if ( !pOtherActor->pPileUpActor && !pOtherActor->pCloseEnt )
		{
			context_other->vVelOther[0] = pOtherActor->Physics.vWishDelta[0] * 20.0f;
			context_other->vVelOther[1] = pOtherActor->Physics.vWishDelta[1] * 20.0f;
		}
		else
		{
			context_other->vVelOther[0] = 0.0f;
			context_other->vVelOther[1] = 0.0f;
		}

		if ( bOtherClose && !self->pCloseEnt && level.gentities[pOtherActor->Physics.iHitEntnum].sentient )
		{
			self->pCloseEnt = pOtherActor->ent;
		}
	}
	else
	{
		if ( context_other->fPosDeltaLengthSqrd >= context->fDodgePosDeltaLengthSqrd )
		{
			return false;
		}

		if ( !( self->Physics.iTraceMask & CONTENTS_BODY ) )
		{
			return false;
		}

		if ( Actor_IsEnemy( self, other ) )
		{
			return true;
		}

		Vector2Copy( other->ent->client->ps.velocity, context_other->vVelOther );
	}

	otherIsMoving = Vec2LengthSq( context_other->vVelOther ) >= 1.0f;
	bPileUpSelf = self->pPileUpActor == self;
	slowDown = true;

	if ( !bPileUpSelf && otherIsMoving )
	{
		if ( context_other->fPosDeltaLengthSqrd >= context->fIntervalSqrd )
		{
			return false;
		}

		if ( Dot2Product( context->vVelSelf, context_other->vVelOther ) < 0.0f )
		{
			if ( !context->bPileUp && ( selfIsMoving || !bOtherClose ) )
			{
				if ( self->ent->s.number <= other->ent->s.number )
				{
					return false;
				}

				slowDown = false;
			}
		}
		else
		{
			if ( context_other->fScale + context->fDeltaCorrection <= 0.0f )
			{
				return false;
			}

			if ( pOtherActor && self->ent->s.number > other->ent->s.number )
			{
				const float *vDelta = context_other->vDelta;
				if ( Dot2Product( vDelta, context_other->vVelOther ) < context->fDeltaCorrection )
				{
					return false;
				}
			}
		}
	}

	if ( pOtherActor )
	{
		Actor_AddToList( context->dodgeEntities, &context->dodgeEntityCount, ARRAY_COUNT( context->dodgeEntities ), pOtherActor );
	}

	if ( context_other->fPosDeltaLengthSqrd >= context->fDodgePosDeltaLengthSqrd )
	{
		return false;
	}

	if ( bPileUpSelf || !otherIsMoving )
	{
		return true;
	}

	if ( context_other->fPosDeltaLengthSqrd >= context->fSlowDownPosDeltaLengthSqrd )
	{
		return false;
	}

	if ( !slowDown )
	{
		return true;
	}

	context->fSlowDownPosDeltaLengthSqrd = context_other->fPosDeltaLengthSqrd;
	context->pSlowDownOther = other;
	context->vVelSlowDownOther[0] = context_other->vVelOther[0];
	context->vVelSlowDownOther[1] = context_other->vVelOther[1];
	return false;
}

static bool Actor_TeamMoveTryDodge( team_move_context_t *context, team_move_other_context_t *context_other )
{
	actor_t *self;
	path_t *pPath;
	sentient_t *other;
	float valLT;
	float dist;
	float minDistSq;
	bool bStillDodging;
	vec2_t vForwardStartPos;

	self = context->self;
	other = context_other->other;
	pPath = &self->Path;
	dist = context->vVelDirSelf[0] * context_other->vDelta[1] - context->vVelDirSelf[1] * context_other->vDelta[0];
	minDistSq = 900.0f - dist * dist;

	if ( minDistSq <= 0.0f )
	{
		return false;
	}

	valLT = Dot2Product( context->vVelDirSelf, context_other->vDelta ) - pPath->fLookaheadDist;

	if ( valLT > 0.0f && valLT * valLT >= minDistSq + 1406.25f - 900.0f )
	{
		return false;
	}

	if ( context->bFailedLookahead )
	{
		return true;
	}

	bStillDodging = false;
	context_other->fScale = context_other->fScale / context->fVelSelfSqrd;
	VectorMA2( context_other->vDelta, -context_other->fScale, context->vVelSelf, context_other->vPerp );

	if ( other->ent->s.number == pPath->wDodgeEntity )
	{
		if ( context->bPileUp )
		{
			if ( ( pPath->wDodgeCount || ( pPath->flags & 2 ) )
				&& !Path_CompleteLookahead( pPath )
				&& sqrtf( context_other->fPosDeltaLengthSqrd ) + 37.5f > pPath->fLookaheadDist )
			{
				return true;
			}
		}
		else if ( self->moveMode && level.time < self->iTeamMoveDodgeTime )
		{
			if ( context_other->fScale <= 0.0f || Vec2LengthSq( context_other->vPerp ) >= 900.0f )
			{
				return false;
			}

			bStillDodging = true;
		}
	}

	if ( !bStillDodging && Vec2LengthSq( context_other->vPerp ) >= 1406.25f )
	{
		if ( context_other->fPosDeltaLengthSqrd >= 3600.0f )
		{
			return false;
		}

		if ( !Path_GetForwardStartPos( pPath, context->vOrgSelf, vForwardStartPos ) )
		{
			return false;
		}

		Vector2Subtract( context_other->vOrgOther, vForwardStartPos, context_other->vDelta );
	}
	else if ( !bStillDodging && context_other->fScale <= 0.0f )
	{
		if ( context_other->fPosDeltaLengthSqrd >= 3600.0f )
		{
			return false;
		}

		if ( !Path_GetForwardStartPos( pPath, context->vOrgSelf, vForwardStartPos ) )
		{
			return true;
		}

		Vector2Subtract( context_other->vOrgOther, vForwardStartPos, context_other->vDelta );
	}
	else
	{
		if ( !Path_GetForwardStartPos( pPath, context->vOrgSelf, vForwardStartPos ) )
		{
			return true;
		}

		Vector2Subtract( context_other->vOrgOther, vForwardStartPos, context_other->vDelta );

		if ( Dot2Product( context->vVelSelf, context_other->vDelta ) <= 0.0f )
		{
			return true;
		}
	}

	context_other->fScale = Dot2Product( pPath->forwardLookaheadDir2D, context_other->vDelta );

	if ( context_other->fScale <= 0.0f )
	{
		return false;
	}

	VectorMA2( context_other->vDelta, -context_other->fScale, pPath->forwardLookaheadDir2D, context_other->vPerp );

	if ( Vec2LengthSq( context_other->vPerp ) >= 900.0f )
	{
		return false;
	}

	return true;
}

static bool Actor_TeamMoveConsiderSlowDown( team_move_context_t *context, ai_teammove_t *eResult )
{
	actor_t *pSlowDownOtherActor;
	bool bOtherRunning;
	bool bOtherWalking;

	if ( context->fSlowDownPosDeltaLengthSqrd < context->fDodgePosDeltaLengthSqrd )
	{
		pSlowDownOtherActor = context->pSlowDownOther->ent->actor;

		if ( !pSlowDownOtherActor || Dot2Product( context->vVelSelf, context->vVelSlowDownOther ) < 0.0f )
		{
			context->self->iTeamMoveWaitTime = level.time + ACTOR_TEAMMOVE_WAIT_TIME;
			return false;
		}

		bOtherRunning = pSlowDownOtherActor->moveMode == 3;
		bOtherWalking = pSlowDownOtherActor->moveMode == 2 && context->fSlowDownPosDeltaLengthSqrd >= context->fWalkIntervalSqrd;

		if ( pSlowDownOtherActor->eAnimMode == AI_ANIM_MOVE_CODE && ( bOtherRunning || bOtherWalking ) )
		{
			*eResult = AI_TEAMMOVE_SLOW_DOWN;
			return true;
		}

		context->fDodgePosDeltaLengthSqrd = context->fSlowDownPosDeltaLengthSqrd;
		context->pDodgeOther = context->pSlowDownOther;
	}

	return true;
}

static ai_teammove_t Actor_TeamMoveNoDodge( team_move_context_t *context, ai_teammove_t eResult )
{
	actor_t *self;
	path_t *pPath;

	self = context->self;
	pPath = &self->Path;

	if ( !context->bFailedLookahead && context->pSlowDownOther
		&& Vec2LengthSq( context->vVelSlowDownOther ) < context->fVelSelfSqrd )
	{
		if ( !pPath->wDodgeCount )
		{
			pPath->wDodgeCount = -1;
		}

		pPath->wDodgeEntity = context->pSlowDownOther->ent->s.number;
		return AI_TEAMMOVE_TRAVEL;
	}

	if ( pPath->wDodgeCount && pPath->wDodgeEntity != ENTITYNUM_NONE
		&& ( pPath->wDodgeCount >= 0 || !( pPath->fLookaheadDist < 37.5f ) )
		&& Vec2DistanceSq( level.gentities[pPath->wDodgeEntity].r.currentOrigin, context->vOrgSelf ) < 3600.0f )
	{
		return eResult;
	}

	if ( pPath->wDodgeCount < 0 )
	{
		pPath->wDodgeCount = 0;
	}

	if ( pPath->wDodgeEntity != ENTITYNUM_NONE )
	{
		pPath->wDodgeEntity = ENTITYNUM_NONE;

		if ( !self->moveMode && level.time >= self->iTeamMoveDodgeTime )
		{
			return AI_TEAMMOVE_WAIT;
		}
	}

	self->iTeamMoveDodgeTime = 0;
	return eResult;
}

static ai_teammove_t __fastcall Actor_GetTeamMoveStatus( actor_t *self, unsigned char bUseInterval, unsigned char bAllowGoalPileUp )
{
	team_move_context_t context;
	team_move_other_context_t context_other;
	actor_t *pOtherActor;
	sentient_t *other;
	vec3_t vOrgDodge;
	vec3_t vOrgDodgeStart;
	vec3_t vOrgDodgeEnd;
	vec2_t vDodgeDelta;
	vec2_t vAwayDelta;
	vec3_t vNewOrgSelf;
	ai_teammove_t eResult;
	int mask;
	int startIndex;
	bool bCheckWait;
	qboolean bCheckLookahead;
	path_t *pPath = &self->Path;

	VectorCopy( self->ent->r.currentOrigin, context.vOrgSelf );
	eResult = AI_TEAMMOVE_TRAVEL;

	if ( Actor_TeamMoveCheckWaitTimer( self, &eResult ) )
	{
		return AI_TEAMMOVE_WAIT;
	}

	context.self = self;

	if ( Actor_TeamMoveCalcMovementDir( &context, &eResult ) )
	{
		return eResult;
	}

	Actor_CalcInterval( self, bUseInterval, &context.fIntervalSqrd, &context.fWalkIntervalSqrd );
	context.fMaxIntervalSqrd = I_fmax( context.fIntervalSqrd, context.fVelSelfSqrd );
	context.bPileUp = self->pPileUpActor || ( bAllowGoalPileUp && Actor_IsAtGoal( self ) );
	context.fDodgePosDeltaLengthSqrd = context.fMaxIntervalSqrd;
	context.dodgeEntityCount = 0;
	context.pDodgeOther = NULL;
	context.fSlowDownPosDeltaLengthSqrd = context.fIntervalSqrd;
	context.pSlowDownOther = NULL;
	context.bFailedLookahead = Path_FailedLookahead( pPath );
	if ( self->moveMode )
		context.fDeltaCorrection = context.fVelSelfSqrd * ( 0.1f * 0.1f );
	else
		context.fDeltaCorrection = 0.0f;

	for ( other = level.sentients; other < &level.sentients[MAX_ACTORS + 1]; other++ )
	{
		if ( !other->inuse )
		{
			continue;
		}

		context_other.other = other;

		if ( Actor_TeamMoveShouldTryDodgeSentient( &context, &context_other ) && Actor_TeamMoveTryDodge( &context, &context_other ) )
		{
			Actor_TeamMoveSetDodge( &context, &context_other );
		}
	}

	if ( context.pSlowDownOther && !Actor_TeamMoveConsiderSlowDown( &context, &eResult ) )
	{
		return AI_TEAMMOVE_WAIT;
	}

	Actor_ClearPileUp( self );

	if ( !context.pDodgeOther || ai_noDodge->current.boolean )
	{
		return Actor_TeamMoveNoDodge( &context, eResult );
	}

	if ( pPath->wDodgeEntity != context.pDodgeOther->ent->s.number )
	{
		self->iTeamMoveDodgeTime = 0;

		if ( pPath->wDodgeCount < 0 )
		{
			pPath->wDodgeCount = 0;
		}

		pPath->wDodgeEntity = context.pDodgeOther->ent->s.number;
	}

	if ( Actor_IsEnemy( self, context.pDodgeOther ) )
	{
		if ( context.fDodgePosDeltaLengthSqrd >= 1406.25f )
		{
			return eResult;
		}

		if ( Actor_GetTargetSentient( self ) == context.pDodgeOther )
		{
			Actor_ClearPath( self );
		}

		self->iTeamMoveWaitTime = level.time + ACTOR_TEAMMOVE_WAIT_TIME;
		return AI_TEAMMOVE_WAIT;
	}

	pOtherActor = context.pDodgeOther->ent->actor;
	VectorCopy( context.pDodgeOther->ent->r.currentOrigin, vOrgDodge );

	bCheckWait = false;

	if ( !self->moveMode )
	{
		if ( !( pPath->flags & 2 ) )
		{
			goto needCheckWait;
		}
	}
	else if ( pPath->flags & 2 )
	{
		goto tryDodge;
	}

	if ( pPath->fLookaheadDist < 60.0f && !Path_CompleteLookahead( pPath ) )
	{
needCheckWait:
		bCheckWait = true;
		goto checkPileUp;
	}

tryDodge:
	while ( true )
	{
		if ( level.time < self->iTeamMoveDodgeTime )
		{
			return eResult;
		}

		startIndex = pPath->wPathLen - 1;
		if ( pPath->wDodgeCount > 0 )
		{
			startIndex -= pPath->wDodgeCount;
		}
		if ( startIndex > pPath->lookaheadNextNode )
		{
			startIndex = pPath->lookaheadNextNode;
		}
		if ( startIndex == pPath->wPathLen - 1 )
		{
			if ( Vec2DistanceSq( pPath->vCurrPoint, context.vOrgSelf ) >= context.fDodgePosDeltaLengthSqrd )
			{
				goto trimDone;
			}
			startIndex--;
		}
		while ( startIndex >= pPath->wNegotiationStartNode )
		{
			if ( Vec2DistanceSq( pPath->pts[startIndex].vOrigPoint, context.vOrgSelf ) >= context.fDodgePosDeltaLengthSqrd )
			{
				break;
			}
			startIndex--;
		}
trimDone:
		if ( pPath->fLookaheadDistToNextNode != 0.0f && sqrtf( context.fDodgePosDeltaLengthSqrd ) + 37.5f <= pPath->fLookaheadDist )
		{
			bCheckLookahead = qtrue;
		}
		else
		{
			bCheckLookahead = qfalse;

			if ( startIndex < pPath->wNegotiationStartNode )
			{
				goto failedDodge;
			}
		}

		vDodgeDelta[0] = context.vVelDirSelf[1] * 37.5f;
		vDodgeDelta[1] = context.vVelDirSelf[0] * -37.5f;
		vOrgDodgeStart[0] = vOrgDodge[0] - context.vVelDirSelf[0] * 37.5f;
		vOrgDodgeStart[1] = vOrgDodge[1] - context.vVelDirSelf[1] * 37.5f;
		vOrgDodgeStart[2] = vOrgDodge[2];
		vOrgDodgeStart[0] += vDodgeDelta[0];
		vOrgDodgeStart[1] += vDodgeDelta[1];
		vOrgDodgeEnd[0] = context.vVelDirSelf[0] * 75.0f + vOrgDodgeStart[0];
		vOrgDodgeEnd[1] = context.vVelDirSelf[1] * 75.0f + vOrgDodgeStart[1];
		vOrgDodgeEnd[2] = vOrgDodge[2];
		if ( pOtherActor )
		{
			mask = self->Physics.iTraceMask | CONTENTS_NONCOLLIDING;
		}
		else
		{
			mask = self->Physics.iTraceMask | CONTENTS_NONCOLLIDING | CONTENTS_ACTOR;
		}

		if ( context.fDodgePosDeltaLengthSqrd < 1406.25f )
		{
			vAwayDelta[0] = vOrgDodge[0] - context.vOrgSelf[0];
			vAwayDelta[1] = vOrgDodge[1] - context.vOrgSelf[1];

			if ( Vec2Normalize( vAwayDelta ) < 37.5f )
			{
				vNewOrgSelf[0] = vOrgDodge[0] - vAwayDelta[0] * 37.5f;
				vNewOrgSelf[1] = vOrgDodge[1] - vAwayDelta[1] * 37.5f;
				vNewOrgSelf[2] = vOrgDodge[2];
				Path_PredictionTraceCheckForEntities( context.vOrgSelf, vNewOrgSelf, context.dodgeEntities, context.dodgeEntityCount,
					self->ent->s.number, mask, context.vOrgSelf );
			}
		}

		if ( !Path_AttemptDodge( pPath, context.vOrgSelf, vOrgDodgeStart, vOrgDodgeEnd, startIndex,
			context.dodgeEntities, context.dodgeEntityCount, self->ent->s.number, mask, bCheckLookahead ) )
		{
			vDodgeDelta[0] *= 2.0f;
			vDodgeDelta[1] *= 2.0f;
			vOrgDodgeStart[0] -= vDodgeDelta[0];
			vOrgDodgeStart[1] -= vDodgeDelta[1];
			vOrgDodgeEnd[0] -= vDodgeDelta[0];
			vOrgDodgeEnd[1] -= vDodgeDelta[1];

			if ( !Path_AttemptDodge( pPath, context.vOrgSelf, vOrgDodgeStart, vOrgDodgeEnd, startIndex,
				context.dodgeEntities, context.dodgeEntityCount, self->ent->s.number, mask, bCheckLookahead ) )
			{
				goto failedDodge;
			}
		}

		self->iTeamMoveDodgeTime = level.time + 1000;
		return self->moveMode ? eResult : AI_TEAMMOVE_WAIT;

failedDodge:
		if ( pOtherActor && self->eSubState == STATE_EXPOSED_COMBAT
			&& ( pOtherActor->eSubState != STATE_EXPOSED_COMBAT || !Actor_HasPath( pOtherActor ) ) )
		{
			goto dodge;
		}

		if ( context.fDodgePosDeltaLengthSqrd >= 1406.25f )
		{
			if ( self->moveMode )
			{
				return eResult;
			}

			if ( context.fDodgePosDeltaLengthSqrd >= 3600.0f
				&& ( pPath->fLookaheadDist >= 60.0f || Path_CompleteLookahead( pPath ) ) )
			{
				goto dodge;
			}
		}

		if ( pPath->wDodgeCount < 0 )
		{
			if ( pPath->fLookaheadDist < 60.0f && !Path_CompleteLookahead( pPath ) )
			{
				goto failsafe;
			}
		}
		else if ( !pPath->wDodgeCount && pOtherActor )
		{
			if ( pOtherActor->eAnimMode == AI_ANIM_MOVE_CODE && !pOtherActor->moveMode && Actor_IsAtGoal( pOtherActor ) )
			{
				goto dodge;
			}

			if ( pOtherActor->eState[pOtherActor->iStateLevel] == AIS_SCRIPTEDANIM
				|| pOtherActor->eState[pOtherActor->iStateLevel] == AIS_CUSTOMANIM )
			{
				goto dodge;
			}
		}

		if ( !( level.time / ACTOR_TEAMMOVE_WAIT_TIME % ( 2000 / ACTOR_TEAMMOVE_WAIT_TIME ) ) )
		{
			if ( pPath->wDodgeCount < 0 )
			{
failsafe:
				if ( pOtherActor && ( pOtherActor->eAnimMode == AI_ANIM_MOVE_CODE
					|| pOtherActor->eState[pOtherActor->iStateLevel] == AIS_SCRIPTEDANIM
					|| pOtherActor->eState[pOtherActor->iStateLevel] == AIS_CUSTOMANIM ) )
				{
					goto dodge;
				}

				pPath->wDodgeCount = 0;
			}
			else if ( !pPath->wDodgeCount && !context.bFailedLookahead )
			{
				pPath->wDodgeCount = -1;
			}
			else
			{
				Actor_ClearPath( self );
			}
		}

		if ( !pOtherActor || pOtherActor->pPileUpEnt != self->ent )
		{
			self->pPileUpActor = self;
			self->pPileUpEnt = context.pDodgeOther->ent;
		}

		self->iTeamMoveWaitTime = level.time + ACTOR_TEAMMOVE_WAIT_TIME;
		return AI_TEAMMOVE_WAIT;

dodge:
		self->iTeamMoveDodgeTime = level.time + 1000;

		if ( self->moveMode )
		{
			return eResult;
		}

		if ( bCheckWait )
		{
			return AI_TEAMMOVE_WAIT;
		}

		eResult = AI_TEAMMOVE_WAIT;

checkPileUp:
		if ( pOtherActor )
		{
			Actor_UpdatePileUp( pOtherActor );

			if ( pOtherActor->pPileUpActor && pOtherActor->pPileUpActor != self && pOtherActor->pPileUpEnt != self->ent
				&& self->eState[self->iStateLevel] != AIS_GRENADE_RESPONSE )
			{
				if ( pPath->wDodgeCount < 0 )
				{
					pPath->wDodgeCount = 0;
				}

				self->pPileUpActor = pOtherActor->pPileUpActor;
				self->pPileUpEnt = pOtherActor->pPileUpEnt;
				self->iTeamMoveWaitTime = level.time + ACTOR_TEAMMOVE_WAIT_TIME;
				self->iTeamMoveDodgeTime = 0;
				return AI_TEAMMOVE_WAIT;
			}
		}
	}
}

void Actor_MoveAlongPathWithTeam( actor_t *self, unsigned char bRun, unsigned char bUseInterval, unsigned char bAllowGoalPileUp )
{
	bool wasMoving;

	wasMoving = Actor_IsMoving( self );

	if ( !wasMoving )
	{
		self->eAnimMode = AI_ANIM_MOVE_CODE;
		self->moveMode = 0;
	}

	switch ( Actor_GetTeamMoveStatus( self, bUseInterval, bAllowGoalPileUp ) )
	{
	case AI_TEAMMOVE_TRAVEL:
		if ( bRun )
		{
			Actor_AnimTryRun( self );
			break;
		}

	case AI_TEAMMOVE_SLOW_DOWN:
		Actor_AnimTryWalk( self );
		break;

	case AI_TEAMMOVE_WAIT:
		Actor_AnimStop( self, &g_scr_data.anim.stop );
		return;

	default:
		return;
	}

	if ( !wasMoving && Actor_IsMoving( self ) )
	{
		Actor_ClearMoveHistory( self );
		self->ent->flags &= ~( FL_DODGE_LEFT | FL_DODGE_RIGHT );
		self->Path.iPathEndTime = 0;
	}
}
