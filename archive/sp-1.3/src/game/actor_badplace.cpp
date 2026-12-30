#include "g_local.h"
#include <algorithm>

static const float BADPLACE_FLEE_DIST = 100.0f;
static const float BADPLACE_METRIC_SCALE = 0.9f;

ALIGNED(128) badplace_t g_badplaces[32];

void Path_UpdateBadPlaceCount( badplace_t *place, int delta )
{
	switch ( place->type )
	{
	case 1:
		Path_UpdateArcBadPlaceCount( &place->parms.arc, place->teamflags, delta );
		break;
	}

	if ( delta > 0 )
	{
		Actor_BadPlacesChanged();
	}
}

void Actor_BadPlace_UpdateFleeingActors();

static void Path_FreeBadPlace( int index )
{
	if ( index < 0 )
	{
		return;
	}

	Path_UpdateBadPlaceCount( &g_badplaces[index], -1 );
	g_badplaces[index].type = 0;
	Scr_SetString( &g_badplaces[index].name, 0 );
}

int Path_FindBadPlace( unsigned int name )
{
	int i;

	for ( i = 0; i < (int)ARRAY_COUNT( g_badplaces ); i++ )
	{
		if ( g_badplaces[i].name == name )
		{
			return i;
		}
	}

	return -1;
}

static badplace_t *Path_AllocBadPlace( unsigned int name, int duration )
{
	int endtime;
	int i;

	if ( name )
	{
		Path_FreeBadPlace( Path_FindBadPlace( name ) );
	}

	endtime = level.time + duration;

	if ( duration <= 0 )
	{
		if ( !name )
		{
			Scr_Error( "anonymous bad places must have a duration" );
			return NULL;
		}

		endtime = INT_MAX;
	}
	else if ( duration < 250 )
	{
		Com_Printf( "^3WARNING: A badplace was created with duration [%.2f second], which is less than the ping time [%.2f second]\n", duration * 0.001f, 0.25f );
	}

	for ( i = 0; i < (int)ARRAY_COUNT( g_badplaces ); i++ )
	{
		if ( !g_badplaces[i].type )
		{
			Scr_SetString( &g_badplaces[i].name, name );
			g_badplaces[i].endtime = endtime;
			return &g_badplaces[i];
		}
	}

	Scr_Error( va( "too many bad places (more than %i)", ARRAY_COUNT( g_badplaces ) ) );
	return NULL;
}

void Path_RemoveBadPlace( unsigned int name )
{
	Path_FreeBadPlace( Path_FindBadPlace( name ) );
	Actor_BadPlace_UpdateFleeingActors();
}

static void Path_MakeBadPlace( unsigned int name, int duration, int teamflags, int type, badplace_parms_t *parms )
{
	badplace_t *place;

	place = Path_AllocBadPlace( name, duration );

	if ( !place )
	{
		return;
	}

	place->teamflags = teamflags;
	place->type = type;
	place->parms = *parms;
	place->pingTime = level.time;
	Path_UpdateBadPlaceCount( place, 1 );
}

void Path_MakeArcBadPlace( unsigned int name, int duration, int teamflags, badplace_arc_t *arc )
{
	badplace_parms_t parms;

	parms.arc = *arc;
	Path_MakeBadPlace( name, duration, teamflags, 1, &parms );
}

static void Path_DrawBadPlace( badplace_t *place )
{
	vec3_t v0;
	vec3_t v1;
	vec3_t dir0;
	vec3_t dir1;

	switch ( place->type )
	{
	case 1:
		if ( place->parms.arc.angle0 == 0.0f && place->parms.arc.angle1 == 360.0f )
		{
			VectorCopy( place->parms.arc.origin, v0 );
			G_DebugCircle( v0, place->parms.arc.radius, colorRed, qtrue, qtrue, 0 );
			v0[2] -= place->parms.arc.halfheight;
			G_DebugCircle( v0, place->parms.arc.radius, colorRed, qtrue, qtrue, 0 );
			v0[2] += place->parms.arc.halfheight * 2.0f;
			G_DebugCircle( v0, place->parms.arc.radius, colorRed, qtrue, qtrue, 0 );
			v0[2] += place->parms.arc.halfheight * 2.0f;
			G_DebugCircle( v0, place->parms.arc.radius, colorRed, qtrue, qtrue, 0 );
		}
		else
		{
			YawVectors( place->parms.arc.angle0, dir0, NULL );
			YawVectors( place->parms.arc.angle1, dir1, NULL );
			VectorCopy( place->parms.arc.origin, v0 );
			v0[2] -= place->parms.arc.halfheight;
			G_DebugArc( v0, place->parms.arc.radius, place->parms.arc.angle0, place->parms.arc.angle1, colorRed, qtrue, 0 );
			VectorMA( v0, place->parms.arc.radius, dir0, v1 );
			G_DebugLine( v0, v1, colorRed, qtrue, 0 );
			VectorMA( v0, place->parms.arc.radius, dir1, v1 );
			G_DebugLine( v0, v1, colorRed, qtrue, 0 );
			v0[2] += place->parms.arc.halfheight * 2.0f;
			G_DebugArc( v0, place->parms.arc.radius, place->parms.arc.angle0, place->parms.arc.angle1, colorRed, qtrue, 0 );
			VectorMA( v0, place->parms.arc.radius, dir0, v1 );
			G_DebugLine( v0, v1, colorRed, qtrue, 0 );
			VectorMA( v0, place->parms.arc.radius, dir1, v1 );
			G_DebugLine( v0, v1, colorRed, qtrue, 0 );
		}

		break;
	}
}

void Path_InitBadPlaces()
{
	memset( g_badplaces, 0, sizeof( g_badplaces ) );
}

void Path_ShutdownBadPlaces()
{
	int i;

	for ( i = 0; i < ARRAY_COUNT( g_badplaces ); i++ )
	{
		Scr_SetString( &g_badplaces[i].name, 0 );
	}

	memset( g_badplaces, 0, sizeof( g_badplaces ) );
}

void Path_RunBadPlaces()
{
	int i;
	bool freedBadPlace;

	freedBadPlace = false;

	for ( i = 0; i < ARRAY_COUNT( g_badplaces ); i++ )
	{
		if ( !g_badplaces[i].type )
		{
			continue;
		}

		if ( level.time >= g_badplaces[i].endtime )
		{
			Path_FreeBadPlace( i );
			freedBadPlace = true;
			continue;
		}

		if ( level.time - g_badplaces[i].pingTime >= 250 )
		{
			switch ( g_badplaces[i].type )
			{
			case 1:
				Actor_BroadcastArcEvent( NULL, AI_EV_BADPLACE_ARC, g_badplaces[i].teamflags, g_badplaces[i].parms.arc.origin, g_badplaces[i].parms.arc.radius,
					g_badplaces[i].parms.arc.angle0, g_badplaces[i].parms.arc.angle1, g_badplaces[i].parms.arc.halfheight );
				break;
			}

			g_badplaces[i].pingTime = level.time;
		}

		if ( ai_showBadPlaces->current.boolean )
		{
			Path_DrawBadPlace( &g_badplaces[i] );
		}
	}

	if ( freedBadPlace )
	{
		Actor_BadPlace_UpdateFleeingActors();
	}
}

void Actor_Badplace_Ping( actor_t *self )
{
	if ( G_rand() > self->badPlaceAwareness * 32767.0f )
	{
		return;
	}

	self->isInBadPlace = 1;
}

static bool Actor_IsInAnyBadPlace( actor_t *self )
{
	int i;
	badplace_arc_t *arcParam;

	for ( i = 0; i < ARRAY_COUNT( g_badplaces ); i++ )
	{
		if ( !g_badplaces[i].type )
		{
			continue;
		}

		switch ( g_badplaces[i].type )
		{
		case 1:
			arcParam = &g_badplaces[i].parms.arc;

			if ( Actor_IsInsideArc( self, arcParam->origin, arcParam->radius, arcParam->angle0, arcParam->angle1, arcParam->halfheight ) )
			{
				return true;
			}

			break;
		}
	}

	return false;
}

void Actor_BadPlace_UpdateFleeingActors()
{
	actor_t *actor;

	for ( actor = Actor_FirstActor( -1 ); actor; actor = Actor_NextActor( actor, -1 ) )
	{
		if ( actor->eState[actor->iStateLevel] == AIS_BADPLACE_FLEE && !Actor_IsInAnyBadPlace( actor ) )
		{
			actor->isInBadPlace = 0;
		}
	}
}

static float Actor_BadPlace_GetMaximumFleeRadius()
{
	int i;
	float maxFleeDist;

	maxFleeDist = -1.0f;

	for ( i = 0; i < ARRAY_COUNT( g_badplaces ); i++ )
	{
		if ( !g_badplaces[i].type )
		{
			continue;
		}

		switch ( g_badplaces[i].type )
		{
		case 1:
			if ( g_badplaces[i].parms.arc.radius > maxFleeDist )
			{
				maxFleeDist = g_badplaces[i].parms.arc.radius;
			}

			break;
		}
	}

	return maxFleeDist;
}

bool Actor_BadPlace_HasPotentialNodeDuplicates( pathsort_t *potentialNodes, int potentialNodeCount, pathnode_t *checkNode )
{
	int potentialNodeIndex;

	for ( potentialNodeIndex = 0; potentialNodeIndex < potentialNodeCount; potentialNodeIndex++ )
	{
		if ( potentialNodes[potentialNodeIndex].node == checkNode )
		{
			return true;
		}
	}

	return false;
}

static bool Actor_BadPlace_IsNodeInAnyBadPlace( pathnode_t *node )
{
	int badPlaceIndex;
	badplace_arc_t *arcParam;

	for ( badPlaceIndex = 0; badPlaceIndex < ARRAY_COUNT( g_badplaces ); badPlaceIndex++ )
	{
		if ( !g_badplaces[badPlaceIndex].type )
		{
			continue;
		}

		switch ( g_badplaces[badPlaceIndex].type )
		{
		case 1:
			arcParam = &g_badplaces[badPlaceIndex].parms.arc;

			if ( Path_IsNodeInArc( node, arcParam->origin, arcParam->radius, arcParam->angle0, arcParam->angle1, arcParam->halfheight ) )
			{
				return true;
			}

			break;
		}
	}

	return false;
}

static int Actor_BadPlace_FindSafeNodeOutsideBadPlace( actor_t *self, pathsort_t *potentialNodes, float maxFleeDist )
{
	pathsort_t nodes[256];
	int nodeCount;
	int nodeIndex;
	int potentialNodeCount;
	pathnode_t *node;
	float metric;

	nodeCount = Path_NodesInCylinder( self->ent->r.currentOrigin, maxFleeDist, 80.0f, nodes, ARRAY_COUNT( nodes ), -2 );
	potentialNodeCount = 0;

	for ( nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++ )
	{
		node = nodes[nodeIndex].node;

		if ( Actor_BadPlace_IsNodeInAnyBadPlace( node ) || !Path_CanClaimNode( node, self->sentient ) )
		{
			continue;
		}

		// always true, also in the original
		if ( ( node->constant.type | NODE_MASK_COVER ) && !Actor_Cover_IsValidCover( self, node ) )
		{
			continue;
		}

		if ( Actor_BadPlace_HasPotentialNodeDuplicates( potentialNodes, potentialNodeCount, node ) )
		{
			continue;
		}

		metric = Vec3DistanceSq( self->ent->r.currentOrigin, node->constant.vOrigin );

		if ( node->constant.type | NODE_MASK_COVER )
		{
			metric *= BADPLACE_METRIC_SCALE;
		}

		potentialNodes[potentialNodeCount].metric = metric;
		potentialNodes[potentialNodeCount].node = node;
		potentialNodeCount++;
	}

	if ( potentialNodeCount > 1 )
	{
		std::sort( potentialNodes, potentialNodes + potentialNodeCount, Path_CompareNodesIncreasing );
	}

	return potentialNodeCount;
}

static pathnode_t *Actor_BadPlace_FindSafeNodeAlongPath( actor_t *self )
{
	int pathNodeIndex;
	pathnode_t *node;

	if ( !Actor_HasPath( self ) )
	{
		return NULL;
	}

	for ( pathNodeIndex = self->Path.lookaheadNextNode + 1; pathNodeIndex >= 0; pathNodeIndex-- )
	{
		if ( self->Path.pts[pathNodeIndex].iNodeNum <= 0 )
		{
			continue;
		}

		node = Path_ConvertIndexToNode( self->Path.pts[pathNodeIndex].iNodeNum );

		if ( node && !Actor_BadPlace_IsNodeInAnyBadPlace( node ) && Path_CanClaimNode( node, self->sentient ) )
		{
			return node;
		}
	}

	return NULL;
}

static bool Actor_BadPlace_AttemptEscape( actor_t *self )
{
	pathnode_t *safeNode;
	pathsort_t potentialNodes[256];
	int potentialNodeCount;
	int potentialNodeIndex;
	float maxFleeDist;

	maxFleeDist = Actor_BadPlace_GetMaximumFleeRadius();

	if ( maxFleeDist < 0.0f )
	{
		return false;
	}

	maxFleeDist += BADPLACE_FLEE_DIST;
	safeNode = Actor_BadPlace_FindSafeNodeAlongPath( self );

	if ( safeNode && Actor_FindPathToNode( self, safeNode, qtrue ) )
	{
		Actor_ClearKeepClaimedNode( self );
		Sentient_ClaimNode( self->sentient, safeNode );
		return true;
	}

	potentialNodeCount = Actor_BadPlace_FindSafeNodeOutsideBadPlace( self, potentialNodes, maxFleeDist );

	for ( potentialNodeIndex = 0; potentialNodeIndex < potentialNodeCount; potentialNodeIndex++ )
	{
		safeNode = potentialNodes[potentialNodeIndex].node;

		if ( Actor_FindPathToNode( self, safeNode, qtrue ) )
		{
			Actor_ClearKeepClaimedNode( self );
			Sentient_ClaimNode( self->sentient, safeNode );
			return true;
		}
	}

	return false;
}

bool __fastcall Actor_BadPlace_Flee_Start( actor_t *self, ai_state_t ePrevState )
{
	self->isInBadPlace = Actor_BadPlace_AttemptEscape( self );
	return true;
}

void __fastcall Actor_BadPlace_Flee_Finish( actor_t *self, ai_state_t eNextState )
{
}

actor_think_result_t __fastcall Actor_BadPlace_Flee_Think( actor_t *self )
{
	if ( self->isInBadPlace )
	{
		Actor_PreThink( self );
		self->pszDebugInfo = "badplace_flee";

		if ( Actor_HasPath( self ) )
		{
			Actor_SetOrientMode( self, AI_ORIENT_TO_ENEMY_OR_MOTION );
			self->iTeamMoveWaitTime = 0;
			Actor_MoveAlongPathWithTeam( self, qtrue, qfalse, qfalse );

			if ( self->pCloseEnt || self->pPileUpActor )
			{
				Actor_ClearPath( self );
			}
		}
		else if ( Actor_IsInAnyBadPlace( self ) && Actor_BadPlace_AttemptEscape( self ) )
		{
			Actor_AnimStop( self, &g_scr_data.anim.stop );
		}
		else
		{
			self->isInBadPlace = 0;
			Actor_SetState( self, AIS_DEFAULT );
			return ACTOR_THINK_REPEAT;
		}

		Actor_PostThink( self );
		return ACTOR_THINK_DONE;
	}

	Actor_SetState( self, AIS_DEFAULT );
	return ACTOR_THINK_REPEAT;
}
