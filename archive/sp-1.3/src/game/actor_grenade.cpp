#include "g_local.h"

#define MAX_GRENADE_HINTS       512
#define GRENADE_THROW_SPEED     900.0f
#define GRENADE_SIGHT_MASK      ( MASK_MISSILESHOT & ~CONTENTS_WATER )

static const float GRENADE_BLAST_SCALE = 1.1f;
static const float GRENADE_THROW_SPEED_SQRD = GRENADE_THROW_SPEED * GRENADE_THROW_SPEED;
static const float GRENADE_HINT_RADIUS = 192.0f;
static const float GRENADE_HINT_HEIGHT = 10.0f;
static const float GRENADE_PICKUP_DIST = 96.0f;
static const float GRENADE_MOVED_DIST_SQRD = 16.0f;
static const float GRENADE_PICKUP_OFFSET = 32.0f;
static const float GRENADE_LAND_DIST_SQRD = 4.0f;
static const float GRENADE_TRACE_OFFSET = 1.0f;

enum ActorGrenadeReevaluateMode
{
	REEVALUATE_ATTEMP_RETURN = 0,
	REEVALUATE_NO_RETURN = 1
};

static float ACTOR_GRENADE_HINT_DEVIATION_RADIUS = 15.0f;

static vec3_t g_vRefPos;
// Unused; original name unknown.
int agUnref2;
static ALIGNED(128) vec3_t g_vGrenadeHint[MAX_GRENADE_HINTS];

/*
================
SP_info_grenade_hint
================
*/
void SP_info_grenade_hint( gentity_t *ent )
{
	if ( level.iGrenadeHintCount >= ARRAY_COUNT( g_vGrenadeHint ) )
	{
		Com_Error( ERR_DROP, "\x15MAX_GRENADE_HINTS (%i) exceeded\n", MAX_GRENADE_HINTS );
	}

	VectorCopy( ent->r.currentOrigin, g_vGrenadeHint[level.iGrenadeHintCount] );
	level.iGrenadeHintCount++;

	G_FreeEntity( ent );
}

/*
================
Actor_Grenade_IsValidTrajectory

Follows the arc with three sight traces and one last trace to the goal.
================
*/
qboolean __fastcall Actor_Grenade_IsValidTrajectory( actor_t *self, const float *vFrom, const float *vVelocity, const float *vGoal )
{
	trace_t trace;
	vec3_t vMidNear, vApex, vMidFar;
	vec3_t mins = { -1.0f, -1.0f, -1.0f };
	vec3_t maxs = { 1.0f, 1.0f, 1.0f };
	vec3_t endpos;
	float tMidNear, tApex, tMidFar, tLand;
	float tHalfFar;
	float fInvGravity;
	float fDiscriminant;
	int hitNum;

	if ( vVelocity[2] > 0.0f )
	{
		fInvGravity = 1.0f / g_gravity->current.decimal;
		tApex = fInvGravity * vVelocity[2];
		tMidNear = tApex * 0.5f;
		fDiscriminant = ( vFrom[2] - vGoal[2] ) * fInvGravity * 2.0f + tApex * tApex;

		if ( fDiscriminant <= 0.0f )
		{
			return qfalse;
		}

		tHalfFar = sqrtf( fDiscriminant ) * 0.5f;
	}
	else
	{
		tApex = 0.0f;
		tMidNear = 0.0f;
		fDiscriminant = ( vFrom[2] - vGoal[2] ) * g_gravity->current.decimal * 2.0f + vVelocity[2] * vVelocity[2];

		if ( fDiscriminant <= 0.0f )
		{
			return qfalse;
		}

		tHalfFar = ( sqrtf( fDiscriminant ) + vVelocity[2] ) / g_gravity->current.decimal * 0.5f;
	}

	tMidFar = tHalfFar + tApex;
	tLand = tMidFar + tHalfFar;

	if ( I_fabs( tLand * vVelocity[0] + vFrom[0] - vGoal[0] ) > 0.1f )
	{
		return qfalse;
	}

	if ( I_fabs( tLand * vVelocity[1] + vFrom[1] - vGoal[1] ) > 0.1f )
	{
		return qfalse;
	}

	hitNum = 0;

	if ( tApex > 0.0f )
	{
		maxs[2] = tMidNear * tMidNear * g_gravity->current.decimal * 0.125f + 1.0f;

		vMidNear[0] = tMidNear * vVelocity[0] + vFrom[0];
		vMidNear[1] = tMidNear * vVelocity[1] + vFrom[1];
		vMidNear[2] = tMidNear * tMidNear * g_gravity->current.decimal * 1.5f + vFrom[2];
		SV_SightTrace( &hitNum, vFrom, mins, maxs, vMidNear, self->ent->s.number, ENTITYNUM_NONE, GRENADE_SIGHT_MASK );

		if ( hitNum )
		{
			return qfalse;
		}

		vApex[0] = tApex * vVelocity[0] + vFrom[0];
		vApex[1] = tApex * vVelocity[1] + vFrom[1];
		vApex[2] = tApex * g_gravity->current.decimal * tApex * 0.5f + vFrom[2];
		SV_SightTrace( &hitNum, vMidNear, mins, maxs, vApex, self->ent->s.number, ENTITYNUM_NONE, GRENADE_SIGHT_MASK );

		if ( hitNum )
		{
			return qfalse;
		}
	}
	else
	{
		VectorCopy( vFrom, vApex );
	}

	maxs[2] = tHalfFar * tHalfFar * g_gravity->current.decimal * 0.125f + 1.0f;

	vMidFar[0] = tMidFar * vVelocity[0] + vFrom[0];
	vMidFar[1] = tMidFar * vVelocity[1] + vFrom[1];
	vMidFar[2] = ( vVelocity[2] - tMidFar * g_gravity->current.decimal * 0.5f ) * tMidFar + vFrom[2];
	SV_SightTrace( &hitNum, vApex, mins, maxs, vMidFar, self->ent->s.number, ENTITYNUM_NONE, GRENADE_SIGHT_MASK );

	if ( hitNum )
	{
		return qfalse;
	}

	G_TraceCapsule( &trace, vMidFar, mins, maxs, vGoal, self->ent->s.number, GRENADE_SIGHT_MASK );

	if ( trace.fraction == 1.0f )
	{
		return qtrue;
	}

	if ( trace.entityNum == ENTITYNUM_WORLD )
	{
		Vec3Lerp( vMidFar, vGoal, trace.fraction, endpos );
		return Vec3DistanceSq( vGoal, endpos ) < GRENADE_LAND_DIST_SQRD;
	}

	sentient_t *sentient = level.gentities[trace.entityNum].sentient;
	if ( !sentient || sentient->eTeam != Sentient_EnemyTeam( self->sentient->eTeam ) )
	{
		return qfalse;
	}

	return qtrue;
}

/*
================
Actor_Grenade_GetTossFromPosition
================
*/
void __fastcall Actor_Grenade_GetTossFromPosition( actor_t *self, const float *vStandPos, const float *vOffset, float *vFrom )
{
	vec3_t vOffsetWorld;
	vec3_t axis[3];

	AnglesToAxis( self->ent->r.currentAngles, axis );
	MatrixTransformVector( vOffset, axis, vOffsetWorld );
	VectorAdd( vStandPos, vOffsetWorld, vFrom );
}

/*
================
Actor_Grenade_GetTossPositions

Aims short of the target so that the grenade can bounce the rest of the way.
================
*/
void __fastcall Actor_Grenade_GetTossPositions( const float *vFrom, const float *vTargetPos, float *vLand, int grenadeWPID )
{
	WeaponDef *weapDef;
	trace_t trace;
	vec_t fBounceCoefficient;
	vec3_t vStart, vEnd;
	vec3_t vDelta;
	byte surfType;

	weapDef = BG_GetWeaponDef( grenadeWPID );

	VectorCopy( vTargetPos, vStart );
	vStart[2] += GRENADE_TRACE_OFFSET;
	VectorCopy( vTargetPos, vEnd );
	vEnd[2] -= GRENADE_TRACE_OFFSET;
	G_MissileTrace( &trace, vStart, vEnd, ENTITYNUM_NONE, MASK_SOLID );

	if ( trace.fraction == 1.0f )
	{
		surfType = 0;
	}
	else
	{
		surfType = SURF_TYPEINDEX( trace.surfaceFlags );
	}

	fBounceCoefficient = ( weapDef->perpendicularBounce[surfType] - weapDef->parallelBounce[surfType] ) * 0.9397f + weapDef->parallelBounce[surfType];
	fBounceCoefficient = 1.0f - fBounceCoefficient;

	VectorSubtract( vTargetPos, vFrom, vDelta );
	VectorScale( vDelta, fBounceCoefficient, vDelta );
	VectorAdd( vFrom, vDelta, vLand );
}

/*
================
Actor_Grenade_GetTossPositionsFromHints
================
*/
bool __fastcall Actor_Grenade_GetTossPositionsFromHints( const float *vFrom, const float *vTargetPos, unsigned int method, float *vLand )
{
	vec3_t hintFromDelta;
	vec3_t hintTargetDelta;
	float hintTargetDist;
	int hintIndex;
	int closestHintIndex;
	float closestHintDist;
	float fCosHalfArc;

	fCosHalfArc = cosf( ( ai_debugGrenadeHintArc->current.decimal * 0.5f + 180.0f ) * 0.017453292f );

	if ( level.iGrenadeHintCount > 0 )
	{
		closestHintIndex = -1;
		closestHintDist = FLT_MAX;

		for ( hintIndex = 0; hintIndex < level.iGrenadeHintCount; hintIndex++ )
		{
			if ( g_vGrenadeHint[hintIndex][2] - GRENADE_HINT_HEIGHT < vTargetPos[2] )
			{
				continue;
			}

			Vector2Subtract( g_vGrenadeHint[hintIndex], vTargetPos, hintTargetDelta );
			hintTargetDist = Vec2Normalize( hintTargetDelta );

			if ( hintTargetDist > GRENADE_HINT_RADIUS )
			{
				continue;
			}

			Vector2Subtract( g_vGrenadeHint[hintIndex], vFrom, hintFromDelta );
			Vec2Normalize( hintFromDelta );

			if ( Dot2Product( hintFromDelta, hintTargetDelta ) > fCosHalfArc )
			{
				continue;
			}

			if ( hintTargetDist < closestHintDist )
			{
				closestHintIndex = hintIndex;
				closestHintDist = hintTargetDist;
			}
		}

		if ( closestHintIndex >= 0 )
		{
			VectorCopy( g_vGrenadeHint[closestHintIndex], vLand );
			return true;
		}
	}

	return false;
}

/*
================
Actor_Grenade_CheckMaximumEnergyToss
================
*/
qboolean __fastcall Actor_Grenade_CheckMaximumEnergyToss( actor_t *self, const float *vFrom, const float *vLand, qboolean bLob, float *vVelOut )
{
	vec_t fTotalDistSqrd;
	vec_t fVelSqrdConst;
	vec_t fDiscriminant;
	vec_t fTotalTime;
	vec3_t vDelta;

	VectorSubtract( vLand, vFrom, vDelta );
	fTotalDistSqrd = Vec3LengthSq( vDelta );

	if ( fTotalDistSqrd < 1.0f )
	{
		return qfalse;
	}

	fVelSqrdConst = GRENADE_THROW_SPEED_SQRD - vDelta[2] * g_gravity->current.decimal;
	fDiscriminant = fVelSqrdConst * fVelSqrdConst - g_gravity->current.decimal * g_gravity->current.decimal * fTotalDistSqrd;

	if ( fDiscriminant < 0.0f )
	{
		return qfalse;
	}

	if ( bLob )
	{
		fTotalTime = sqrtf( ( fVelSqrdConst + sqrtf( fDiscriminant ) ) * 2.0f ) / g_gravity->current.decimal;
	}
	else
	{
		fTotalTime = sqrtf( ( fVelSqrdConst - sqrtf( fDiscriminant ) ) * 2.0f ) / g_gravity->current.decimal;
	}

	vVelOut[0] = ( 1.0f / fTotalTime ) * vDelta[0];
	vVelOut[1] = ( 1.0f / fTotalTime ) * vDelta[1];
	vVelOut[2] = fTotalTime * g_gravity->current.decimal * 0.5f + ( 1.0f / fTotalTime ) * vDelta[2];

	return Actor_Grenade_IsValidTrajectory( self, vFrom, vVelOut, vLand );
}

/*
================
Actor_Grenade_CheckInfiniteEnergyToss
================
*/
qboolean __fastcall Actor_Grenade_CheckInfiniteEnergyToss( actor_t *self, const float *vFrom, const float *vLand, float *vVelOut )
{
	vec_t fTotalTime;
	vec3_t vDelta;

	VectorSubtract( vLand, vFrom, vDelta );
	fTotalTime = sqrtf( Vec3Length( vDelta ) * g_gravity->current.decimal * 2.0f ) / g_gravity->current.decimal;

	vVelOut[0] = ( 1.0f / fTotalTime ) * vDelta[0];
	vVelOut[1] = ( 1.0f / fTotalTime ) * vDelta[1];
	vVelOut[2] = fTotalTime * g_gravity->current.decimal * 0.5f + ( 1.0f / fTotalTime ) * vDelta[2];

	return Actor_Grenade_IsValidTrajectory( self, vFrom, vVelOut, vLand );
}

/*
================
Actor_Grenade_CheckMinimumEnergyToss
================
*/
qboolean __fastcall Actor_Grenade_CheckMinimumEnergyToss( actor_t *self, const float *vFrom, const float *vLand, float *vVelOut )
{
	vec_t fTotalDist;
	vec_t fTotalTime;
	vec3_t vDelta;

	VectorSubtract( vLand, vFrom, vDelta );
	fTotalDist = Vec3Length( vDelta );

	if ( ( vDelta[2] + fTotalDist ) * g_gravity->current.decimal > GRENADE_THROW_SPEED_SQRD )
	{
		return qfalse;
	}

	fTotalTime = sqrtf( fTotalDist / g_gravity->current.decimal * 2.0f );

	vVelOut[0] = ( 1.0f / fTotalTime ) * vDelta[0];
	vVelOut[1] = ( 1.0f / fTotalTime ) * vDelta[1];
	vVelOut[2] = fTotalTime * g_gravity->current.decimal * 0.5f + ( 1.0f / fTotalTime ) * vDelta[2];

	return Actor_Grenade_IsValidTrajectory( self, vFrom, vVelOut, vLand );
}

/*
================
Actor_Grenade_CheckGrenadeHintToss

Looks for an arc that goes through a hint and still lands near vLand.
================
*/
qboolean __fastcall Actor_Grenade_CheckGrenadeHintToss( actor_t *self, const float *vFrom, const float *vLand, float *vVelOut )
{
	int i;
	vec3_t vDeltaLand;
	vec3_t vDeltaHint;
	vec3_t vLandActual;
	vec3_t vDeltaActual;
	vec_t fDistLand;
	vec_t fHeightLand;
	vec_t fDistHint;
	vec_t fHeightHint;
	vec_t fDeterminant;
	vec_t fScale;
	vec_t fVelXY, fVelZ;

	if ( !level.iGrenadeHintCount )
	{
		return qfalse;
	}

	VectorSubtract( vLand, vFrom, vDeltaLand );
	fHeightLand = vDeltaLand[2];
	fDistLand = Vec2Length( vDeltaLand );

	for ( i = 0; i < level.iGrenadeHintCount; i++ )
	{
		VectorSubtract( g_vGrenadeHint[i], vFrom, vDeltaHint );

		if ( DotProduct( vDeltaHint, vDeltaLand ) < 0.0f )
		{
			continue;
		}

		fDistHint = Vec2Normalize( vDeltaHint );

		if ( fDistHint >= fDistLand || fDistHint == 0.0f )
		{
			continue;
		}

		fHeightHint = vDeltaHint[2];
		vDeltaHint[2] = 0.0f;
		VectorMA( vFrom, fDistLand, vDeltaHint, vLandActual );
		vLandActual[2] = vLand[2];

		VectorSubtract( vLand, vLandActual, vDeltaActual );

		if ( Vec2LengthSq( vDeltaActual ) > GRENADE_HINT_RADIUS * GRENADE_HINT_RADIUS )
		{
			continue;
		}

		fDeterminant = fDistHint * fHeightLand - fHeightHint * fDistLand;

		if ( fDeterminant >= 0.0f )
		{
			continue;
		}

		fScale = g_gravity->current.decimal / fDeterminant * -0.5f;
		fVelXY = sqrtf( ( fDistLand - fDistHint ) * fScale * fDistHint * fDistLand );
		fVelZ = ( fHeightHint * fDistLand * fDistLand - Square( fDistHint ) * fHeightLand ) / fVelXY * fScale;

		if ( fVelZ * fVelZ + fVelXY * fVelXY > GRENADE_THROW_SPEED_SQRD )
		{
			continue;
		}

		VectorScale( vDeltaHint, fVelXY, vVelOut );
		vVelOut[2] = fVelZ;

		if ( Actor_Grenade_IsValidTrajectory( self, vFrom, vVelOut, vLandActual ) )
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
================
compare_desperate_hints
================
*/
int compare_desperate_hints( const void *pe0, const void *pe1 )
{
	const float *p0 = (const float *)pe0;
	const float *p1 = (const float *)pe1;
	vec3_t delta0;
	vec3_t delta1;
	float fDistSqrd0;
	float fDistSqrd1;

	VectorSubtract( p0, g_vRefPos, delta0 );
	fDistSqrd0 = Vec3LengthSq( delta0 );
	VectorSubtract( p1, g_vRefPos, delta1 );
	fDistSqrd1 = Vec3LengthSq( delta1 );

	if ( fDistSqrd0 < fDistSqrd1 )
	{
		return -1;
	}

	if ( fDistSqrd0 > fDistSqrd1 )
	{
		return 1;
	}

	return 0;
}

/*
================
Actor_Grenade_CheckDesperateToss

Throws at the closest hint that can be reached.
================
*/
qboolean __fastcall Actor_Grenade_CheckDesperateToss( actor_t *self, const float *vFrom, float *vVelOut )
{
	int i;

	if ( level.iGrenadeHintCount > 0 )
	{
		VectorCopy( vFrom, g_vRefPos );
		qsort( g_vGrenadeHint, level.iGrenadeHintCount, sizeof( g_vGrenadeHint[0] ), compare_desperate_hints );

		for ( i = 0; i < level.iGrenadeHintCount; i++ )
		{
			if ( Actor_Grenade_CheckMaximumEnergyToss( self, vFrom, g_vGrenadeHint[i], qfalse, vVelOut ) )
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

/*
================
Actor_Grenade_CheckToss
================
*/
qboolean __fastcall Actor_Grenade_CheckToss( actor_t *self, const float *vStandPos, const float *vOffset, unsigned int method, float *vPosOut, float *vVelOut, qboolean bRechecking )
{
	vec3_t vEnemyPos;
	vec3_t vEnemyVel;
	vec3_t vTargetPos;

	if ( !self->sentient->enemy )
	{
		return qfalse;
	}

	if ( g_gravity->current.decimal <= 0.0f )
	{
		return qfalse;
	}

	if ( self->pGrenade && !bRechecking )
	{
		return qfalse;
	}

	Sentient_GetOrigin( self->sentient->enemy, vEnemyPos );
	Sentient_GetVelocity( self->sentient->enemy, vEnemyVel );
	VectorAdd( vEnemyPos, vEnemyVel, vTargetPos );

	VectorCopy( vTargetPos, self->vGrenadeTargetPos );
	self->bGrenadeTargetValid = qtrue;
	Scr_SetString( &self->GrenadeTossMethod, method );

	return Actor_Grenade_CheckTossPos( self, vStandPos, vOffset, vTargetPos, method, vPosOut, vVelOut, bRechecking );
}

/*
================
Actor_Grenade_CheckTossPos
================
*/
qboolean __fastcall Actor_Grenade_CheckTossPos( actor_t *self, const float *vStandPos, const float *vOffset, const float *vTargetPos, unsigned int method, float *vPosOut, float *vVelOut, qboolean bRechecking )
{
	vec3_t vLand;
	vec3_t vHintLand;
	qboolean bValid;
	bool tossToHints;
	trace_t trace;

	if ( g_gravity->current.decimal <= 0.0f )
	{
		return qfalse;
	}

	if ( self->pGrenade && !bRechecking )
	{
		return qfalse;
	}

	if ( !Actor_Grenade_IsSafeTarget( self, vTargetPos, self->iGrenadeWeaponIndex ) )
	{
		return qfalse;
	}

	Actor_Grenade_GetTossFromPosition( self, vStandPos, vOffset, vPosOut );
	G_MissileTrace( &trace, vPosOut, vTargetPos, ENTITYNUM_NONE, MASK_SOLID );

	if ( trace.fraction == 1.0f )
	{
		Actor_Grenade_GetTossPositions( vPosOut, vTargetPos, vLand, self->iGrenadeWeaponIndex );
	}
	else
	{
		tossToHints = false;

		if ( level.iGrenadeHintCount > 0 )
		{
			tossToHints = Actor_Grenade_GetTossPositionsFromHints( vPosOut, vTargetPos, method, vHintLand );
		}

		if ( tossToHints )
		{
			vLand[0] = G_flrand( vHintLand[0] - ACTOR_GRENADE_HINT_DEVIATION_RADIUS, vHintLand[0] + ACTOR_GRENADE_HINT_DEVIATION_RADIUS );
			vLand[1] = G_flrand( vHintLand[1] - ACTOR_GRENADE_HINT_DEVIATION_RADIUS, vHintLand[1] + ACTOR_GRENADE_HINT_DEVIATION_RADIUS );
			vLand[2] = G_flrand( vHintLand[2] - ACTOR_GRENADE_HINT_DEVIATION_RADIUS, vHintLand[2] + ACTOR_GRENADE_HINT_DEVIATION_RADIUS );
		}
		else
		{
			Actor_Grenade_GetTossPositions( vPosOut, vTargetPos, vLand, self->iGrenadeWeaponIndex );
		}
	}

	bValid = qfalse;

	if ( Vec3DistanceSq( vPosOut, vLand ) == 0.0f )
	{
		return qfalse;
	}

	if ( method == scr_const.min_energy )
	{
		bValid = Actor_Grenade_CheckMinimumEnergyToss( self, vPosOut, vLand, vVelOut );
	}
	else if ( method == scr_const.min_time )
	{
		bValid = Actor_Grenade_CheckMaximumEnergyToss( self, vPosOut, vLand, qfalse, vVelOut );
	}
	else if ( method == scr_const.max_time )
	{
		bValid = Actor_Grenade_CheckMaximumEnergyToss( self, vPosOut, vLand, qtrue, vVelOut );
	}
	else if ( method == scr_const.infinite_energy )
	{
		bValid = Actor_Grenade_CheckInfiniteEnergyToss( self, vPosOut, vLand, vVelOut );
	}
	else
	{
		Scr_Error( va( "checkGrenadeThrow: method must be 'min energy', 'min time', or 'max time' - value passed in was %s", SL_ConvertToString( method ) ) );
	}

	return bValid;
}

/*
================
Actor_Grenade_IsSafeTarget

False when the blast would also reach a sentient that is not an enemy.
================
*/
qboolean __fastcall Actor_Grenade_IsSafeTarget( actor_t *self, const float *vTargetPos, int iWeapID )
{
	int iTeamFlags;
	sentient_t *pAlly;
	vec3_t vAllyPos;
	vec3_t vDelta;
	WeaponDef *weapDef;
	vec_t fMinSafeDistSqrd;

	weapDef = BG_GetWeaponDef( iWeapID );

	// The radius is not squared, but it is compared with a squared distance.
	fMinSafeDistSqrd = weapDef->explosionRadius * GRENADE_BLAST_SCALE;
	iTeamFlags = ~( 1 << Sentient_EnemyTeam( self->sentient->eTeam ) );

	for ( pAlly = Sentient_FirstSentient( iTeamFlags ); pAlly; pAlly = Sentient_NextSentient( pAlly, iTeamFlags ) )
	{
		Sentient_GetOrigin( pAlly, vAllyPos );

		VectorSubtract( vTargetPos, vAllyPos, vDelta );

		if ( Vec3LengthSq( vDelta ) <= fMinSafeDistSqrd )
		{
			return qfalse;
		}
	}

	return qtrue;
}

/*
================
Actor_PredictGrenadeLandPos
================
*/
static void __fastcall Actor_PredictGrenadeLandPos( gentity_t *pGrenade )
{
	vec3_t vLandPos;
	int clipmask;
	int timeAtRest;
	qboolean bLanded;

	if ( pGrenade->grenade.predictLandPos[0] != 0.0f
		|| pGrenade->grenade.predictLandPos[1] != 0.0f
		|| pGrenade->grenade.predictLandPos[2] != 0.0f )
	{
		return;
	}

	clipmask = pGrenade->clipmask;
	pGrenade->clipmask &= ~( CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY );
	bLanded = G_PredictMissile( pGrenade, pGrenade->nextthink - level.time, vLandPos, qtrue, &timeAtRest );
	pGrenade->grenade.predictLandTime = timeAtRest;

	if ( !bLanded )
	{
		VectorCopy( pGrenade->r.currentOrigin, pGrenade->grenade.predictLandPos );
	}
	else
	{
		VectorCopy( vLandPos, pGrenade->grenade.predictLandPos );
	}

	pGrenade->clipmask = clipmask;
}

/*
================
Actor_Grenade_IsPointSafe
================
*/
qboolean __fastcall Actor_Grenade_IsPointSafe( actor_t *self, const float *vPoint )
{
	WeaponDef *weapDef;
	float fRadius;

	weapDef = BG_GetWeaponDef( self->pGrenade->s.weapon );
	fRadius = weapDef->explosionRadius * GRENADE_BLAST_SCALE;
	return !G_CanRadiusDamageFromPos( self->ent, vPoint, self->pGrenade->grenade.predictLandPos, fRadius, qtrue );
}

/*
================
Actor_Grenade_AttemptEscape
================
*/
void __fastcall Actor_Grenade_AttemptEscape( actor_t *self, qboolean bForceAbortPath )
{
	float fMinSafeRadius;
	bool bSelfThrown;
	WeaponDef *weapDef;
	pathnode_t *coverNode;

	bSelfThrown = self->pGrenade->parent == self->ent;
	Actor_Grenade_DropIfHeld( self );

	if ( !self->sentient->enemy
		&& self->pGrenade->parent
		&& self->pGrenade->parent->sentient
		&& self->pGrenade->parent->sentient != self->sentient )
	{
		Actor_GetPerfectInfo( self, self->pGrenade->parent->sentient );
		Sentient_SetEnemy( self->sentient, self->pGrenade->parent->sentient, qtrue );
	}

	weapDef = BG_GetWeaponDef( self->pGrenade->s.weapon );
	fMinSafeRadius = weapDef->explosionRadius * GRENADE_BLAST_SCALE;

	if ( !bForceAbortPath && Actor_HasPath( self )
		&& !Path_EncroachesPoint2D( &self->Path, self->ent->r.currentOrigin, self->pGrenade->grenade.predictLandPos, fMinSafeRadius * fMinSafeRadius ) )
	{
		Actor_SetSubState( self, STATE_GRENADE_FLEE );
		return;
	}

	if ( bSelfThrown )
	{
		Actor_FindPathToGoal( self );

		if ( Actor_HasPath( self ) && Actor_Grenade_IsPointSafe( self, self->Path.vFinalGoal ) )
		{
			Actor_SetSubState( self, STATE_GRENADE_FLEE );
			return;
		}
	}
	else
	{
		coverNode = Actor_Cover_FindCoverFromPoint( self, self->pGrenade->grenade.predictLandPos, fMinSafeRadius );

		if ( coverNode && Actor_FindPathToNode( self, coverNode, qtrue ) )
		{
			Actor_ClearKeepClaimedNode( self );
			Sentient_ClaimNode( self->sentient, coverNode );
			Actor_SetSubState( self, STATE_GRENADE_TAKECOVER );
			return;
		}
	}

	Actor_FindPathAway( self, self->pGrenade->grenade.predictLandPos, fMinSafeRadius, qtrue, qtrue );

	if ( Actor_HasPath( self ) )
	{
		Actor_SetSubState( self, STATE_GRENADE_FLEE );
		return;
	}

	if ( Actor_IsSuppressed( self ) )
	{
		Actor_FindPathAway( self, self->pGrenade->grenade.predictLandPos, fMinSafeRadius, qfalse, qtrue );

		if ( Actor_HasPath( self ) )
		{
			Actor_SetSubState( self, STATE_GRENADE_FLEE );
			return;
		}
	}

	Actor_SetSubState( self, STATE_GRENADE_COWER );
}

/*
================
Actor_Grenade_AttemptReturn
================
*/
qboolean __fastcall Actor_Grenade_AttemptReturn( actor_t *self )
{
	gentity_t *pGrenade;
	qboolean bCanReturn;
	float fDist;
	vec3_t vVelocity;
	vec3_t vEnemyPos;
	vec3_t vFrom;
	vec3_t vLand;
	vec3_t vDir;
	vec3_t vGrenadePickupPos;
	vec3_t vOffset = { 0.0f, 0.0f, 80.0f };

	pGrenade = self->pGrenade;

	if ( !pGrenade->parent || !pGrenade->parent->sentient )
	{
		return qfalse;
	}

	if ( pGrenade->parent->sentient->eTeam != Sentient_EnemyTeam( self->sentient->eTeam ) )
	{
		return qfalse;
	}

	VectorCopy( pGrenade->grenade.predictLandPos, vFrom );

	if ( self->sentient->enemy )
	{
		Sentient_GetOrigin( self->sentient->enemy, vEnemyPos );
	}
	else
	{
		Sentient_GetOrigin( pGrenade->parent->sentient, vEnemyPos );
	}

	Vector2Subtract( self->ent->r.currentOrigin, pGrenade->grenade.predictLandPos, vDir );
	fDist = Vec2Normalize( vDir );

	if ( fDist > GRENADE_PICKUP_DIST )
	{
		return qfalse;
	}

	if ( self->sentient->enemy )
	{
		Sentient_GetOrigin( self->sentient->enemy, vDir );
		Vector2Subtract( pGrenade->grenade.predictLandPos, vDir, vDir );
		Vec2Normalize( vDir );
	}

	// Stand 32 units behind the grenade, so that the throw passes over it.
	{
		const float *vGrenadePos = pGrenade->grenade.predictLandPos;
		if ( Actor_PointAt( self->ent->r.currentOrigin, vGrenadePos ) )
		{
			VectorCopy( vGrenadePos, vGrenadePickupPos );
		}
		else
		{
			vGrenadePickupPos[0] = vDir[0] * GRENADE_PICKUP_OFFSET + vGrenadePos[0];
			vGrenadePickupPos[1] = vDir[1] * GRENADE_PICKUP_OFFSET + vGrenadePos[1];
			vGrenadePickupPos[2] = vGrenadePos[2];
		}
	}

	self->bGrenadeTargetValid = qtrue;
	Scr_SetString( &self->GrenadeTossMethod, scr_const.min_energy );
	bCanReturn = Actor_Grenade_CheckTossPos( self, vFrom, vOffset, vEnemyPos, scr_const.min_energy, vLand, vVelocity, qtrue );

	if ( !bCanReturn )
	{
		Scr_SetString( &self->GrenadeTossMethod, scr_const.min_time );
		bCanReturn = Actor_Grenade_CheckTossPos( self, vFrom, vOffset, vEnemyPos, scr_const.min_time, vLand, vVelocity, qtrue );
	}

	if ( !bCanReturn )
	{
		Scr_SetString( &self->GrenadeTossMethod, scr_const.max_time );
		bCanReturn = Actor_Grenade_CheckTossPos( self, vFrom, vOffset, vEnemyPos, scr_const.max_time, vLand, vVelocity, qtrue );
	}

	if ( !bCanReturn )
	{
		self->bGrenadeTargetValid = qfalse;
		bCanReturn = Actor_Grenade_CheckDesperateToss( self, vFrom, vVelocity );
	}

	if ( !bCanReturn )
	{
		return qfalse;
	}

	Actor_FindPath( self, vGrenadePickupPos, qfalse );

	if ( !Actor_HasPath( self ) )
	{
		return qfalse;
	}

	if ( !self->sentient->enemy )
	{
		Actor_GetPerfectInfo( self, self->pGrenade->parent->sentient );
		Sentient_SetEnemy( self->sentient, self->pGrenade->parent->sentient, qtrue );
	}

	self->bGrenadeTossValid = qtrue;
	VectorCopy( vFrom, self->vGrenadeTossPos );
	VectorCopy( vVelocity, self->vGrenadeTossVel );

	if ( self->bGrenadeTargetValid )
	{
		VectorCopy( vEnemyPos, self->vGrenadeTargetPos );
	}

	if ( self->pGrenade->activator != self->ent )
	{
		self->pGrenade->nextthink += 1000;
		self->pGrenade->activator = self->ent;
		Actor_SetSubState( self, STATE_GRENADE_ACQUIRE );
	}

	return qtrue;
}

/*
================
Actor_Grenade_ShouldIgnore

True when the actor already runs away from the grenade or right past it.
================
*/
static bool __fastcall Actor_Grenade_ShouldIgnore( actor_t *self, gentity_t *pGrenade )
{
	vec2_t actorGrenadeDelta;
	float dot;
	sentient_t *sentient;

	if ( !Actor_HasPath( self ) )
	{
		return false;
	}
	if ( Actor_PointAtGoal( self->ent->r.currentOrigin, &self->scriptGoal ) )
	{
		return false;
	}

	Vector2Subtract( pGrenade->grenade.predictLandPos, self->ent->r.currentOrigin, actorGrenadeDelta );
	Vec2Normalize( actorGrenadeDelta );
	dot = Dot2Product( actorGrenadeDelta, self->Path.lookaheadDir );

	if ( dot < 0.0f )
	{
		return true;
	}

	if ( !pGrenade->parent || ( sentient = pGrenade->parent->sentient ) == NULL
		|| sentient->eTeam == Sentient_EnemyTeam( self->sentient->eTeam ) )
	{
		if ( dot > 0.7f )
		{
			return Vec3DistanceSq( pGrenade->grenade.predictLandPos, self->ent->r.currentOrigin ) > GRENADE_MOVED_DIST_SQRD;
		}
	}

	return false;
}

/*
================
Actor_Grenade_DecideResponse
================
*/
void __fastcall Actor_Grenade_DecideResponse( actor_t *self )
{
	if ( self->pGrenade->activator || self->bGrenadeTossValid || !Actor_Grenade_AttemptReturn( self ) )
	{
		Actor_Grenade_AttemptEscape( self, qfalse );
	}
}

/*
================
Actor_Grenade_ReevaluateResponse

Returns true when the actor no longer has to react to the grenade.
================
*/
bool __fastcall Actor_Grenade_ReevaluateResponse( actor_t *self, ActorGrenadeReevaluateMode reevaluateMode )
{
	if ( reevaluateMode == REEVALUATE_ATTEMP_RETURN
		&& Vec2DistanceSq( self->ent->r.currentOrigin, self->pGrenade->r.currentOrigin ) <= GRENADE_PICKUP_DIST * GRENADE_PICKUP_DIST
		&& Actor_Grenade_AttemptReturn( self ) )
	{
		return false;
	}

	if ( self->pGrenade->activator == self->ent && Actor_Grenade_IsPointSafe( self, self->ent->r.currentOrigin ) )
	{
		self->pGrenade->activator = NULL;
		self->pGrenade = NULL;
		Actor_SetState( self, AIS_EXPOSED );
		return true;
	}

	Actor_Grenade_AttemptEscape( self, qtrue );
	return false;
}

/*
================
Actor_GrenadePing

A live grenade is close to the actor.
================
*/
void __fastcall Actor_GrenadePing( actor_t *self, gentity_t *pGrenade )
{
	vec3_t pos;

	if ( self->grenadeAwareness == 0.0f )
	{
		return;
	}

	// Keep the grenade the actor already reacts to.
	if ( self->pGrenade
		&& ( self->pGrenade->grenade.predictLandPos[0] != 0.0f
			|| self->pGrenade->grenade.predictLandPos[1] != 0.0f
			|| self->pGrenade->grenade.predictLandPos[2] != 0.0f ) )
	{
		return;
	}

	if ( G_rand() > self->grenadeAwareness * 32767.0f )
	{
		return;
	}

	self->pGrenade = pGrenade;

	if ( pGrenade->parent )
	{
		sentient_t *sentient = pGrenade->parent->sentient;

		if ( sentient && sentient->eTeam == Sentient_EnemyTeam( self->sentient->eTeam ) )
		{
			Scr_AddEntity( pGrenade );
			Scr_Notify( self->ent, scr_const.grenade_danger, 1 );
		}
	}

	Actor_PredictGrenadeLandPos( pGrenade );

	if ( !Actor_Grenade_ShouldIgnore( self, pGrenade ) )
	{
		Sentient_GetOrigin( self->sentient, pos );

		if ( !Actor_Grenade_IsPointSafe( self, pos ) )
		{
			return;
		}
	}

	self->pGrenade = NULL;
}

/*
================
Actor_GrenadeBounced

A bounce on a body changes the landing spot, so everyone near thinks again.
================
*/
void __fastcall Actor_GrenadeBounced( gentity_t *pGrenade, gentity_t *pHitEnt )
{
	actor_t *pActor;

	if ( !( pHitEnt->r.contents & ( CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY ) ) )
	{
		return;
	}

	VectorClear( pGrenade->grenade.predictLandPos );
	Actor_PredictGrenadeLandPos( pGrenade );

	for ( pActor = Actor_FirstActor( -1 ); pActor; pActor = Actor_NextActor( pActor, -1 ) )
	{
		if ( pActor->pGrenade == pGrenade && pActor->eSimulatedState[0] == AIS_GRENADE_RESPONSE )
		{
			Actor_Grenade_ReevaluateResponse( pActor, REEVALUATE_ATTEMP_RETURN );
		}
	}
}

/*
================
Actor_DissociateGrenade
================
*/
void __fastcall Actor_DissociateGrenade( gentity_t *pGrenade )
{
	actor_t *pActor;

	for ( pActor = Actor_FirstActor( -1 ); pActor; pActor = Actor_NextActor( pActor, -1 ) )
	{
		if ( pActor->pGrenade == pGrenade )
		{
			pActor->pGrenade = NULL;
		}
	}

	pGrenade->activator = NULL;
}

/*
================
Actor_Grenade_Attach
================
*/
void __fastcall Actor_Grenade_Attach( actor_t *self )
{
	const char *model;
	WeaponDef *weapDef;

	weapDef = BG_GetWeaponDef( self->pGrenade->s.weapon );
	model = weapDef->worldModel;
	G_EntDetach( self->ent, model, scr_const.grenade_return_hand_tag );
	G_EntAttach( self->ent, model, scr_const.grenade_return_hand_tag, qfalse );

	if ( self->vGrenadeTossVel[0] != 0.0f || self->vGrenadeTossVel[1] != 0.0f )
	{
		Actor_FaceVector( &self->CodeOrient, self->vGrenadeTossVel );
	}

	Actor_SetOrientMode( self, AI_ORIENT_DONT_CHANGE );
	self->pGrenade->s.pos.trType = TR_STATIONARY;
	self->pGrenade->r.svFlags |= SVF_NOCLIENT;
	self->pGrenade->parent = self->ent;
}

/*
================
Actor_Grenade_Detach
================
*/
void __fastcall Actor_Grenade_Detach( actor_t *self )
{
	WeaponDef *weapDef;
	vec3_t origin;

	weapDef = BG_GetWeaponDef( self->pGrenade->s.weapon );
	G_EntDetach( self->ent, weapDef->worldModel, scr_const.grenade_return_hand_tag );
	G_DObjGetWorldTagPos( self->ent, scr_const.grenade_return_hand_tag, origin );

	VectorCopy( origin, self->pGrenade->r.currentOrigin );
	VectorCopy( origin, self->pGrenade->s.pos.trBase );
	VectorClear( self->pGrenade->s.pos.trDelta );
	self->pGrenade->s.pos.trTime = level.time;
	self->pGrenade->s.pos.trType = TR_GRAVITY;
	self->pGrenade->r.svFlags &= ~SVF_NOCLIENT;
	self->pGrenade->activator = NULL;
	VectorClear( self->pGrenade->grenade.predictLandPos );
}

/*
================
Actor_Grenade_DropIfHeld
================
*/
void __fastcall Actor_Grenade_DropIfHeld( actor_t *self )
{
	if ( self->pGrenade && self->pGrenade->activator == self->ent )
	{
		if ( self->pGrenade->r.svFlags & SVF_NOCLIENT )
		{
			Actor_Grenade_Detach( self );
			SV_LinkEntity( self->pGrenade );
		}

		self->pGrenade->activator = NULL;
	}
}

/*
================
Actor_Grenade_Start
================
*/
bool __fastcall Actor_Grenade_Start( actor_t *self, ai_state_t ePrevState )
{
	if ( !self->pGrenade )
	{
		return false;
	}

	Actor_Grenade_DecideResponse( self );
	return true;
}

/*
================
Actor_Grenade_Finish
================
*/
void __fastcall Actor_Grenade_Finish( actor_t *self, ai_state_t eNextState )
{
	Actor_Grenade_DropIfHeld( self );
}

/*
================
Actor_Grenade_Suspend
================
*/
void __fastcall Actor_Grenade_Suspend( actor_t *self, ai_state_t eNextState )
{
	Actor_Grenade_DropIfHeld( self );
}

/*
================
Actor_Grenade_Resume
================
*/
bool __fastcall Actor_Grenade_Resume( actor_t *self, ai_state_t ePrevState )
{
	if ( self->pGrenade && self->bGrenadeTossValid )
	{
		return true;
	}

	return false;
}

/*
================
Actor_Grenade_Cower
================
*/
static void __fastcall Actor_Grenade_Cower( actor_t *self )
{
	Actor_SetOrientMode( self, AI_ORIENT_DONT_CHANGE );
	Actor_AnimStop( self, &g_scr_data.anim.grenade_cower );
}

/*
================
Actor_Grenade_Combat
================
*/
static void __fastcall Actor_Grenade_Combat( actor_t *self )
{
	if ( !self->sentient->enemy )
	{
		Actor_SetSubState( self, STATE_GRENADE_COWER );
		Actor_Grenade_Cower( self );
		return;
	}

	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY );
	Actor_AnimCombat( self );
}

/*
================
Actor_Grenade_CoverAttack
================
*/
static void __fastcall Actor_Grenade_CoverAttack( actor_t *self )
{
	if ( !self->sentient->enemy )
	{
		Actor_SetSubState( self, STATE_GRENADE_COWER );
		Actor_Grenade_Cower( self );
		return;
	}

	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY );
	Actor_AnimSpecific( self, self->pAttackScriptFunc, AI_ANIM_USE_BOTH_DELTAS, qtrue );
}

/*
================
Actor_Grenade_Flee
================
*/
static void __fastcall Actor_Grenade_Flee( actor_t *self )
{
	if ( !Actor_HasPath( self ) )
	{
		if ( Actor_Grenade_IsPointSafe( self, self->ent->r.currentOrigin ) )
		{
			Actor_SetSubState( self, STATE_GRENADE_COMBAT );
			Actor_Grenade_Combat( self );
		}
		else
		{
			Actor_SetSubState( self, STATE_GRENADE_COWER );
			Actor_Grenade_Cower( self );
		}
	}
	else
	{
		Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION );
		self->iTeamMoveWaitTime = 0;
		Actor_MoveAlongPathWithTeam( self, qtrue, qfalse, qfalse );

		if ( self->pCloseEnt || self->pPileUpActor )
		{
			Actor_ClearPath( self );
		}
	}
}

/*
================
Actor_Grenade_TakeCover
================
*/
static void __fastcall Actor_Grenade_TakeCover( actor_t *self )
{
	if ( !Actor_HasPath( self ) )
	{
		if ( self->sentient->pClaimedNode )
		{
			Actor_Cover_PickAttackScript( self, self->sentient->pClaimedNode, qtrue, &self->pAttackScriptFunc );

			if ( self->pAttackScriptFunc && Actor_Grenade_IsPointSafe( self, self->ent->r.currentOrigin ) )
			{
				Actor_SetSubState( self, STATE_GRENADE_COVERATTACK );
				Actor_Grenade_CoverAttack( self );
				return;
			}
		}

		Actor_SetSubState( self, STATE_GRENADE_FLEE );
		Actor_Grenade_Flee( self );
		return;
	}

	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION );
	self->iTeamMoveWaitTime = 0;
	Actor_MoveAlongPathWithTeam( self, qtrue, qfalse, qfalse );

	if ( self->pCloseEnt || self->pPileUpActor )
	{
		Actor_ClearPath( self );
	}
}

/*
================
Actor_Grenade_ThrowBack
================
*/
static actor_think_result_t __fastcall Actor_Grenade_ThrowBack( actor_t *self )
{
	Actor_ClearPileUp( self );
	Actor_SetAnimScript( self, &g_scr_data.anim.grenade_return_throw, 0, AI_ANIM_MOVE_CODE );
	self->bUseGoalWeight = true;

	if ( !Actor_IsAnimScriptAlive( self ) )
	{
		Actor_SetState( self, AIS_EXPOSED );

		if ( self->pGrenade && self->pGrenade->activator == self->ent && ( self->pGrenade->r.svFlags & SVF_NOCLIENT ) )
		{
			Scr_Error( va( "ai classname '%s' at (%g %g %g) finished the grenade return script without throwing a grenade",
				SL_ConvertToString( self->ent->classname ),
				self->ent->r.currentOrigin[0], self->ent->r.currentOrigin[1], self->ent->r.currentOrigin[2] ) );
		}

		return ACTOR_THINK_REPEAT;
	}

	Actor_UpdateOriginAndAngles( self );
	return ACTOR_THINK_DONE;
}

/*
================
Actor_Grenade_Acquire

Runs to the grenade, faces it and starts the throw once it rests.
================
*/
static actor_think_result_t __fastcall Actor_Grenade_Acquire( actor_t *self )
{
	vec3_t vDelta;
	actor_t *pOther;
	bool requireStateChange;

	requireStateChange = false;

	if ( self->pPileUpEnt )
	{
		Actor_Grenade_AttemptEscape( self, qtrue );
		pOther = self->pPileUpEnt->actor;

		if ( pOther && pOther->pGrenade == self->pGrenade && pOther->eSimulatedState[0] == AIS_GRENADE_RESPONSE )
		{
			Actor_Grenade_ReevaluateResponse( pOther, REEVALUATE_ATTEMP_RETURN );
		}

		requireStateChange = true;
	}
	else if ( self->Physics.iHitEntnum != ENTITYNUM_NONE )
	{
		Actor_Grenade_AttemptEscape( self, qtrue );
		requireStateChange = true;
	}

	if ( requireStateChange )
	{
		if ( self->eSubState == STATE_GRENADE_ACQUIRE )
		{
			Actor_SetSubState( self, STATE_GRENADE_COWER );
		}

		return ACTOR_THINK_REPEAT;
	}

	if ( !Actor_HasPath( self ) )
	{
		if ( Vec2DistanceSq( self->ent->r.currentOrigin, self->Path.vFinalGoal ) > 16.0f
			&& Actor_Grenade_ReevaluateResponse( self, REEVALUATE_NO_RETURN ) )
		{
			return ACTOR_THINK_REPEAT;
		}

		if ( I_fabs( self->ent->r.currentOrigin[2] - self->Path.vFinalGoal[2] ) > 32.0f
			&& Actor_Grenade_ReevaluateResponse( self, REEVALUATE_NO_RETURN ) )
		{
			return ACTOR_THINK_REPEAT;
		}

		VectorSubtract( self->pGrenade->grenade.predictLandPos, self->ent->r.currentOrigin, vDelta );

		if ( Vec2LengthSq( vDelta ) >= 1.0f )
		{
			Actor_FaceVector( &self->CodeOrient, vDelta );
		}

		Actor_SetOrientMode( self, AI_ORIENT_DONT_CHANGE );

		if ( self->pGrenade->grenade.predictLandTime > level.time )
		{
			Actor_PostThink( self );
			return ACTOR_THINK_DONE;
		}

		Actor_SetSubState( self, STATE_GRENADE_THROWBACK );
		return Actor_Grenade_ThrowBack( self );
	}

	Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION );
	Actor_AnimRun( self, &g_scr_data.anim.combat );
	Actor_PostThink( self );
	return ACTOR_THINK_DONE;
}

/*
================
Actor_Grenade_Think
================
*/
actor_think_result_t __fastcall Actor_Grenade_Think( actor_t *self )
{
	if ( !self->pGrenade )
	{
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	Actor_PreThink( self );

	switch ( self->eSubState )
	{
	case STATE_GRENADE_TAKECOVER:
	case STATE_GRENADE_COVERATTACK:
		if ( !self->sentient->pClaimedNode )
		{
			Actor_Grenade_AttemptEscape( self, qtrue );
		}
		break;
	default:
		break;
	}

	switch ( self->eSubState )
	{
	case STATE_GRENADE_FLEE:
		self->pszDebugInfo = "grenade_flee";
		Actor_Grenade_Flee( self );
		break;

	case STATE_GRENADE_TAKECOVER:
		self->pszDebugInfo = "grenade_takecover";
		Actor_Grenade_TakeCover( self );
		break;

	case STATE_GRENADE_COWER:
		self->pszDebugInfo = "grenade_cower";
		Actor_Grenade_Cower( self );
		break;

	case STATE_GRENADE_COMBAT:
		self->pszDebugInfo = "grenade_combat";
		Actor_Grenade_Combat( self );
		break;

	case STATE_GRENADE_COVERATTACK:
		self->pszDebugInfo = "grenade_coverattack";
		Actor_Grenade_CoverAttack( self );
		break;

	case STATE_GRENADE_ACQUIRE:
		self->pszDebugInfo = "grenade_acquire";
		return Actor_Grenade_Acquire( self );

	case STATE_GRENADE_THROWBACK:
		self->pszDebugInfo = "grenade_throwback";
		return Actor_Grenade_ThrowBack( self );
	}

	Actor_PostThink( self );
	return ACTOR_THINK_DONE;
}

/*
================
G_DrawGrenadeHints
================
*/
void G_DrawGrenadeHints()
{
}
