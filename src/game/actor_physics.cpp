#include "g_local.h"

#define MAX_CLIP_PLANES 5
#define OVERCLIP 1.001f
#define MIN_WALK_NORMAL 0.7f
#define MIN_GROUND_SLOPE 0.3f
#define FOOTSTEP_INTERVAL 500

enum SlideMoveResult
{
	SLIDEMOVE_NONE = 0,
	SLIDEMOVE_CLIPPED = 1,
	SLIDEMOVE_WAIT = 2
};

struct actor_physics_local_t
{
	float fFrameTime;
	qboolean bIsWalking;
	qboolean bGroundPlane;
	trace_t groundTrace;
	float fImpactSpeed;
	vec3_t vPrevOrigin;
	vec3_t vPrevVelocity;
	int iTraceMask;
	float stepheight;
};

static actor_physics_t *g_pPhys;
static actor_physics_local_t g_apl;

static void AIPhys_AddTouchEnt( int entityNum )
{
	int i;

	if ( entityNum == ENTITYNUM_WORLD )
		return;
	if ( g_pPhys->iNumTouch == 32 )
		return;

	for ( i = 0; i < g_pPhys->iNumTouch; i++ )
	{
		if ( g_pPhys->iTouchEnts[i] == entityNum )
			return;
	}

	g_pPhys->iTouchEnts[g_pPhys->iNumTouch] = entityNum;
	g_pPhys->iNumTouch++;
}

static void AIPhys_ClipVelocity( const float *in, const float *normal, float *out, float overbounce )
{
	float backoff;

	if ( normal[2] >= MIN_WALK_NORMAL && ( in[0] * in[0] + in[1] * in[1] ) >= ( in[2] * in[2] ) )
	{
		out[2] = -in[0] * normal[0] - in[1] * normal[1];
		out[0] = in[0] * normal[2];
		out[1] = in[1] * normal[2];
		return;
	}

	backoff = Dot2Product( in, normal );
	backoff += in[2] * normal[2];
	if ( backoff < 0.0f )
		backoff *= overbounce;
	else
		backoff /= overbounce;

	out[0] = in[0] - normal[0] * backoff;
	out[1] = in[1] - normal[1] * backoff;
	out[2] = in[2] - normal[2] * backoff;
}

static SlideMoveResult AIPhys_SlideMove( qboolean gravity )
{
	int iBumpCount;
	int numbumps;
	vec3_t dir;
	float d;
	int iNumPlanes;
	vec3_t planes[MAX_CLIP_PLANES];
	vec3_t vClipVelocity;
	int i;
	int j;
	int k;
	trace_t trace;
	vec3_t vEnd;
	float fTimeLeft;
	float fInto;
	vec3_t vEndVelocity;
	vec3_t vEndClipVelocity;

	numbumps = 4;
	VectorCopy( g_pPhys->vVelocity, vEndVelocity );

	if ( gravity )
	{
		vEndVelocity[2] -= g_pPhys->fGravity * g_apl.fFrameTime;
		g_pPhys->vVelocity[2] = ( g_pPhys->vVelocity[2] + vEndVelocity[2] ) * 0.5f;
		if ( g_apl.bGroundPlane )
		{
			AIPhys_ClipVelocity( g_pPhys->vVelocity, g_apl.groundTrace.normal, g_pPhys->vVelocity, OVERCLIP );
		}
	}

	fTimeLeft = g_apl.fFrameTime;
	if ( g_apl.bGroundPlane )
	{
		iNumPlanes = 1;
		VectorCopy( g_apl.groundTrace.normal, planes[0] );
	}
	else
	{
		iNumPlanes = 0;
	}

	Vec3NormalizeTo( g_pPhys->vVelocity, planes[iNumPlanes] );
	iNumPlanes++;

	for ( iBumpCount = 0; iBumpCount < numbumps; iBumpCount++ )
	{
		VectorMA( g_pPhys->vOrigin, fTimeLeft, g_pPhys->vVelocity, vEnd );
		G_TraceCapsule( &trace, g_pPhys->vOrigin, g_pPhys->vMins, g_pPhys->vMaxs, vEnd, g_pPhys->iEntNum, g_apl.iTraceMask );

		if ( trace.fraction > 0.0f )
		{
			Vec3Lerp( g_pPhys->vOrigin, vEnd, trace.fraction, g_pPhys->vOrigin );
			if ( trace.fraction == 1.0f )
				break;
		}
		else if ( trace.startsolid )
		{
			g_pPhys->vVelocity[2] = 0.0f;
			if ( !iBumpCount && g_apl.groundTrace.startsolid )
				return SLIDEMOVE_WAIT;

			if ( g_pPhys->iHitEntnum == ENTITYNUM_NONE )
			{
				g_pPhys->iHitEntnum = trace.entityNum;
				Vector2Copy( g_pPhys->vOrigin, g_pPhys->vHitOrigin );
				g_pPhys->bStuck = 1;
			}
			return SLIDEMOVE_CLIPPED;
		}

		g_pPhys->bDeflected = 1;
		if ( trace.normal[2] < MIN_WALK_NORMAL && g_pPhys->iHitEntnum == ENTITYNUM_NONE
			&& ( trace.normal[0] != 0.0f || trace.normal[1] != 0.0f ) )
		{
			g_pPhys->iHitEntnum = trace.entityNum;
			Vector2Copy( g_pPhys->vOrigin, g_pPhys->vHitOrigin );
			Vector2Copy( trace.normal, g_pPhys->vHitNormal );
			g_pPhys->bStuck = 0;
		}

		AIPhys_AddTouchEnt( trace.entityNum );

		fTimeLeft -= fTimeLeft * trace.fraction;
		if ( iNumPlanes >= MAX_CLIP_PLANES )
		{
			VectorClear( g_pPhys->vVelocity );
			return SLIDEMOVE_CLIPPED;
		}

		for ( i = 0; i < iNumPlanes; i++ )
		{
			if ( DotProduct( trace.normal, planes[i] ) > 0.99 )
			{
				if ( trace.fraction == 0.0f && g_pPhys->iHitEntnum == ENTITYNUM_NONE
					&& ( trace.normal[0] != 0.0f || trace.normal[1] != 0.0f ) )
				{
					g_pPhys->iHitEntnum = trace.entityNum;
					Vector2Copy( g_pPhys->vOrigin, g_pPhys->vHitOrigin );
					Vector2Copy( trace.normal, g_pPhys->vHitNormal );
					g_pPhys->bStuck = 0;
				}
				VectorAdd( g_pPhys->vVelocity, trace.normal, g_pPhys->vVelocity );
				break;
			}
		}

		if ( i < iNumPlanes )
			continue;

		VectorCopy( trace.normal, planes[iNumPlanes] );
		iNumPlanes++;

		for ( i = 0; i < iNumPlanes; i++ )
		{
			fInto = DotProduct( g_pPhys->vVelocity, planes[i] );
			if ( fInto >= 0.1 )
				continue;

			if ( -fInto > g_apl.fImpactSpeed )
				g_apl.fImpactSpeed = -fInto;

			AIPhys_ClipVelocity( g_pPhys->vVelocity, planes[i], vClipVelocity, OVERCLIP );
			AIPhys_ClipVelocity( vEndVelocity, planes[i], vEndClipVelocity, OVERCLIP );

			for ( j = 0; j < iNumPlanes; j++ )
			{
				if ( j == i )
					continue;
				if ( DotProduct( vClipVelocity, planes[j] ) >= 0.1 )
					continue;

				AIPhys_ClipVelocity( vClipVelocity, planes[j], vClipVelocity, OVERCLIP );
				AIPhys_ClipVelocity( vEndClipVelocity, planes[j], vEndClipVelocity, OVERCLIP );

				if ( DotProduct( vClipVelocity, planes[i] ) >= 0.0f )
					continue;

				Vec3Cross( planes[i], planes[j], dir );
				Vec3Normalize( dir );
				d = DotProduct( dir, g_pPhys->vVelocity );
				VectorScale( dir, d, vClipVelocity );

				Vec3Cross( planes[i], planes[j], dir );
				Vec3Normalize( dir );
				d = vEndVelocity[0] * dir[0] + vEndVelocity[1] * dir[1] + vEndVelocity[2] * dir[2];
				VectorScale( dir, d, vEndClipVelocity );

				for ( k = 0; k < iNumPlanes; k++ )
				{
					if ( k == i || k == j )
						continue;
					if ( DotProduct( vClipVelocity, planes[k] ) >= 0.1 )
						continue;

					VectorClear( g_pPhys->vVelocity );
					return SLIDEMOVE_CLIPPED;
				}
			}

			if ( g_pPhys->iHitEntnum == ENTITYNUM_NONE )
			{
				Vector2Subtract( vClipVelocity, g_pPhys->vVelocity, dir );
				g_pPhys->iHitEntnum = trace.entityNum;
				Vector2Copy( g_pPhys->vOrigin, g_pPhys->vHitOrigin );
				Vector2Copy( dir, g_pPhys->vHitNormal );
				g_pPhys->bStuck = 0;
			}

			VectorCopy( vClipVelocity, g_pPhys->vVelocity );
			VectorCopy( vEndClipVelocity, vEndVelocity );
			break;
		}
	}

	if ( gravity )
	{
		VectorCopy( vEndVelocity, g_pPhys->vVelocity );
	}

	return ( iBumpCount != 0 ) ? SLIDEMOVE_CLIPPED : SLIDEMOVE_NONE;
}

static qboolean AIPhys_StepSlideMove( qboolean gravity )
{
	vec3_t start_o;
	vec3_t start_v;
	trace_t trace;
	vec3_t up;
	vec3_t endpos;
	vec3_t down;
	float stepSize;
	SlideMoveResult result;
	actor_physics_t saved_pPhys;
	actor_physics_local_t saved_apl;

	VectorCopy( g_pPhys->vOrigin, start_o );
	VectorCopy( g_pPhys->vVelocity, start_v );

	result = AIPhys_SlideMove( gravity );
	if ( result == SLIDEMOVE_NONE )
		return qtrue;
	if ( result == SLIDEMOVE_WAIT )
		return qfalse;

	stepSize = g_apl.stepheight;
	if ( g_pPhys->vVelocity[2] > 0.0f && !g_apl.bIsWalking )
	{
		VectorCopy( start_o, down );
		down[2] -= g_apl.stepheight;
		G_TraceCapsule( &trace, start_o, g_pPhys->vMins, g_pPhys->vMaxs, down, g_pPhys->iEntNum, g_apl.iTraceMask );
		if ( trace.fraction == 1.0f || trace.normal[2] < MIN_WALK_NORMAL )
			return qtrue;
	}

	VectorCopy( start_o, up );
	up[2] += stepSize;
	G_TraceCapsule( &trace, start_o, g_pPhys->vMins, g_pPhys->vMaxs, up, g_pPhys->iEntNum, g_apl.iTraceMask );
	if ( trace.allsolid )
		return trace.fraction != 0.0f;

	saved_pPhys = *g_pPhys;
	saved_apl = g_apl;

	g_pPhys->iHitEntnum = ENTITYNUM_NONE;
	g_apl.bGroundPlane = qfalse;
	Vec3Lerp( start_o, up, trace.fraction, endpos );
	VectorCopy( endpos, g_pPhys->vOrigin );
	VectorCopy( start_v, g_pPhys->vVelocity );

	result = AIPhys_SlideMove( gravity );
	if ( result == SLIDEMOVE_WAIT )
	{
		*g_pPhys = saved_pPhys;
		g_apl = saved_apl;
		return qtrue;
	}

	VectorCopy( g_pPhys->vOrigin, down );
	down[2] = g_pPhys->vOrigin[2] + ( start_o[2] - endpos[2] );
	G_TraceCapsule( &trace, g_pPhys->vOrigin, g_pPhys->vMins, g_pPhys->vMaxs, down, g_pPhys->iEntNum, g_apl.iTraceMask );
	if ( !trace.startsolid )
	{
		Vec3Lerp( g_pPhys->vOrigin, down, trace.fraction, g_pPhys->vOrigin );
	}

	if ( trace.fraction < 1.0 )
	{
		if ( trace.normal[2] < MIN_GROUND_SLOPE )
		{
			*g_pPhys = saved_pPhys;
			g_apl = saved_apl;
			return qtrue;
		}
		AIPhys_ClipVelocity( g_pPhys->vVelocity, trace.normal, g_pPhys->vVelocity, OVERCLIP );
		if ( I_fmax( start_o[2], saved_pPhys.vOrigin[2] ) + 0.1f < g_pPhys->vOrigin[2] )
		{
			g_pPhys->iHitEntnum = ENTITYNUM_NONE;
		}
	}

	return qtrue;
}

static qboolean AIPhys_AirMove()
{
	if ( g_apl.bGroundPlane )
	{
		AIPhys_ClipVelocity( g_pPhys->vVelocity, g_apl.groundTrace.normal, g_pPhys->vVelocity, OVERCLIP );
	}
	return AIPhys_StepSlideMove( qtrue );
}

static qboolean AIPhys_WalkMove()
{
	float oldVel[2];
	float oldSpeed;

	Vec2Scale( g_pPhys->vWishDelta, 1.0f / g_apl.fFrameTime, g_pPhys->vVelocity );
	g_pPhys->vVelocity[2] = 0.0f;

	oldSpeed = Vec2Length( g_pPhys->vVelocity );
	Vector2Copy( g_pPhys->vVelocity, oldVel );

	AIPhys_ClipVelocity( g_pPhys->vVelocity, g_apl.groundTrace.normal, g_pPhys->vVelocity, OVERCLIP );

	if ( Dot2Product( oldVel, g_pPhys->vVelocity ) > 0.0f )
	{
		Vec3Normalize( g_pPhys->vVelocity );
		VectorScale( g_pPhys->vVelocity, oldSpeed, g_pPhys->vVelocity );
	}

	if ( g_pPhys->vVelocity[0] == 0.0f && g_pPhys->vVelocity[1] == 0.0f && g_apl.bGroundPlane )
		return qtrue;

	return AIPhys_StepSlideMove( qfalse );
}

static qboolean AIPhys_ZOnlyPhysicsMove()
{
	Vec2Scale( g_pPhys->vWishDelta, 1.0f / g_apl.fFrameTime, g_pPhys->vVelocity );
	g_pPhys->vVelocity[2] = 0.0f;
	return AIPhys_StepSlideMove( qtrue );
}

static void AIPhys_NoClipMove()
{
	VectorAdd( g_pPhys->vOrigin, g_pPhys->vWishDelta, g_pPhys->vOrigin );
}

static void AIPhys_NoGravityMove()
{
	VectorScale( g_pPhys->vWishDelta, ( 1.0f / g_apl.fFrameTime ), g_pPhys->vVelocity );
	AIPhys_SlideMove( qfalse );
}

static void AIPhys_GroundTrace()
{
	vec3_t start;
	vec3_t end;
	trace_t trace;
	float dropDist;
	float groundZ;

	start[0] = g_pPhys->vOrigin[0];
	start[1] = g_pPhys->vOrigin[1];
	start[2] = g_pPhys->vOrigin[2] + 0.25f;

	end[0] = g_pPhys->vOrigin[0];
	end[1] = g_pPhys->vOrigin[1];
	if ( g_pPhys->vVelocity[2] <= 0.0f && g_pPhys->groundEntNum != ENTITYNUM_NONE )
		dropDist = g_apl.stepheight;
	else
		dropDist = 0.25f;
	end[2] = g_pPhys->vOrigin[2] - dropDist;

	G_TraceCapsule( &trace, start, g_pPhys->vMins, g_pPhys->vMaxs, end, g_pPhys->iEntNum, g_apl.iTraceMask );
	g_apl.groundTrace = trace;

	if ( trace.startsolid )
	{
		if ( trace.contents & CONTENTS_BODY )
		{
			AIPhys_AddTouchEnt( trace.entityNum );
			g_apl.iTraceMask &= ~CONTENTS_BODY;
			G_TraceCapsule( &trace, start, g_pPhys->vMins, g_pPhys->vMaxs, end, g_pPhys->iEntNum, g_apl.iTraceMask );
			g_apl.groundTrace = trace;
		}
		if ( trace.startsolid )
		{
			VectorCopy( g_pPhys->vOrigin, start );
			G_TraceCapsule( &trace, start, g_pPhys->vMins, g_pPhys->vMaxs, end, g_pPhys->iEntNum, g_apl.iTraceMask );
			g_apl.groundTrace = trace;
			if ( trace.startsolid )
			{
				g_pPhys->groundEntNum = trace.entityNum;
				g_apl.bGroundPlane = qfalse;
				g_apl.bIsWalking = qtrue;
				return;
			}
		}
	}

	if ( trace.fraction == 1.0 )
	{
		g_pPhys->groundEntNum = ENTITYNUM_NONE;
		g_apl.bGroundPlane = qfalse;
		g_apl.bIsWalking = qfalse;
		return;
	}

	if ( g_pPhys->vVelocity[2] > 0.0f && DotProduct( g_pPhys->vVelocity, trace.normal ) > 10.0f )
	{
		g_pPhys->groundEntNum = ENTITYNUM_NONE;
		g_apl.bGroundPlane = qfalse;
		g_apl.bIsWalking = qfalse;
		return;
	}

	if ( trace.normal[2] < MIN_WALK_NORMAL )
	{
		g_pPhys->groundEntNum = ENTITYNUM_NONE;
		g_apl.bGroundPlane = qtrue;
		g_apl.bIsWalking = qfalse;
		if ( g_pPhys->iHitEntnum == ENTITYNUM_NONE && ( trace.normal[0] != 0.0f || trace.normal[1] != 0.0f ) )
		{
			g_pPhys->iHitEntnum = trace.entityNum;
			Vector2Copy( g_pPhys->vOrigin, g_pPhys->vHitOrigin );
			Vector2Copy( trace.normal, g_pPhys->vHitNormal );
			g_pPhys->bStuck = 0;
		}
		return;
	}

	groundZ = start[2] + ( end[2] - start[2] ) * trace.fraction;
	if ( groundZ < g_pPhys->vOrigin[2] || g_pPhys->ePhysicsType == AIPHYS_ZONLY_PHYSICS_RELATIVE )
	{
		g_pPhys->vOrigin[2] = groundZ;
	}

	g_apl.bGroundPlane = qtrue;
	g_apl.bIsWalking = qtrue;
	g_pPhys->groundEntNum = trace.entityNum;
	AIPhys_AddTouchEnt( trace.entityNum );
}

static void AIPhys_Footsteps()
{
	int timer;
	gentity_t *ent;
	team_t enemyTeam;

	timer = g_pPhys->iFootstepTimer;
	g_pPhys->iFootstepTimer = 0;

	if ( g_pPhys->groundEntNum == ENTITYNUM_NONE )
		return;
	if ( g_pPhys->ePhysicsType != AIPHYS_NORMAL_ABSOLUTE
		&& g_pPhys->ePhysicsType != AIPHYS_NORMAL_RELATIVE
		&& g_pPhys->ePhysicsType != AIPHYS_ZONLY_PHYSICS_RELATIVE )
		return;

	g_pPhys->iFootstepTimer = g_pPhys->iMsec + timer;
	if ( g_pPhys->iFootstepTimer < FOOTSTEP_INTERVAL )
		return;

	ent = &level.gentities[g_pPhys->iEntNum];
	enemyTeam = Sentient_EnemyTeam( ent->sentient->eTeam );
	Actor_BroadcastPointEvent( ent, AI_EV_FOOTSTEP, 1 << enemyTeam, g_pPhys->vOrigin, 0.0f );
	g_pPhys->iFootstepTimer %= FOOTSTEP_INTERVAL;
}

void AIPhys_FoliageSounds()
{
	float xyspeed;
	float speedFrac;
	int interval;
	vec3_t vVelocity;
	vec3_t mins;
	vec3_t maxs;
	trace_t trace;

	VectorCopy( g_pPhys->vVelocity, vVelocity );
	xyspeed = Vec2Length( vVelocity );
	if ( xyspeed < bg_foliagesnd_minspeed->current.value )
	{
		if ( g_pPhys->foliageSoundTime + bg_foliagesnd_resetinterval->current.integer < level.time )
			g_pPhys->foliageSoundTime = 0;
		return;
	}

	speedFrac = ( xyspeed - bg_foliagesnd_minspeed->current.value )
		/ ( bg_foliagesnd_maxspeed->current.value - bg_foliagesnd_minspeed->current.value );
	if ( speedFrac > 1.0f )
		speedFrac = 1.0f;

	interval = (int)( ( bg_foliagesnd_fastinterval->current.integer - bg_foliagesnd_slowinterval->current.integer ) * speedFrac
		+ bg_foliagesnd_slowinterval->current.integer );
	if ( g_pPhys->foliageSoundTime + interval >= level.time )
		return;

	mins[0] = g_pPhys->vMins[0] * 0.75f;
	mins[1] = g_pPhys->vMins[1] * 0.75f;
	mins[2] = g_pPhys->vMins[2] * 0.75f;
	maxs[0] = g_pPhys->vMaxs[0] * 0.75f;
	maxs[1] = g_pPhys->vMaxs[1] * 0.75f;
	maxs[2] = g_pPhys->vMaxs[2] * 0.9f;

	G_TraceCapsule( &trace, g_pPhys->vOrigin, mins, maxs, g_pPhys->vOrigin, g_pPhys->iEntNum, CONTENTS_FOILAGE );
	if ( trace.startsolid )
	{
		G_AddEvent( &g_entities[g_pPhys->iEntNum], EV_FOLIAGE_SOUND, 0 );
		g_pPhys->foliageSoundTime = level.time;
	}
}

qboolean Actor_Physics( actor_physics_t *pPhys )
{
	qboolean bSuccess;

	g_pPhys = pPhys;
	pPhys->iHitEntnum = ENTITYNUM_NONE;
	pPhys->iNumTouch = 0;
	pPhys->bDeflected = 0;

	if ( pPhys->groundEntNum == ENTITYNUM_WORLD && VectorCompare( pPhys->vWishDelta, vec3_origin ) )
	{
		VectorClear( pPhys->vVelocity );
		return qtrue;
	}

	memset( &g_apl, 0, sizeof( g_apl ) );
	g_apl.iTraceMask = g_pPhys->iTraceMask;
	VectorCopy( g_pPhys->vOrigin, g_apl.vPrevOrigin );
	VectorCopy( g_pPhys->vVelocity, g_apl.vPrevVelocity );
	g_apl.fFrameTime = g_pPhys->iMsec * 0.001f;
	g_apl.stepheight = pPhys->prone ? 10.0f : 18.0f;

	pPhys->bHasGroundPlane = qfalse;
	pPhys->groundplaneSlope = 0.0f;

	if ( g_pPhys->ePhysicsType == AIPHYS_NOCLIP )
	{
		AIPhys_NoClipMove();
		return qtrue;
	}
	if ( pPhys->ePhysicsType == AIPHYS_NOGRAVITY )
	{
		AIPhys_NoGravityMove();
		return qtrue;
	}

	AIPhys_GroundTrace();

	if ( g_pPhys->ePhysicsType == AIPHYS_ZONLY_PHYSICS_RELATIVE )
		bSuccess = AIPhys_ZOnlyPhysicsMove();
	else if ( g_apl.bIsWalking )
		bSuccess = AIPhys_WalkMove();
	else
		bSuccess = AIPhys_AirMove();

	if ( g_apl.bGroundPlane && g_apl.groundTrace.normal[2] >= MIN_GROUND_SLOPE )
	{
		g_pPhys->bHasGroundPlane = qtrue;
		g_pPhys->groundplaneSlope = g_apl.groundTrace.normal[2];
		g_pPhys->iSurfaceType = SURF_TYPEINDEX( g_apl.groundTrace.surfaceFlags );
	}
	else
	{
		g_pPhys->iSurfaceType = 0;
	}

	return bSuccess;
}

void __fastcall Actor_PostPhysics( actor_physics_t *pPhys )
{
	g_pPhys = pPhys;
	if ( pPhys->bIsAlive )
		AIPhys_Footsteps();
	AIPhys_FoliageSounds();
}
