#include "g_local.h"

static const float COVER_SEARCH_RADIUS = 768.0f;
static const float COVER_SEARCH_HEIGHT = 80.0f;
static const float COVER_MAX_DIST_SQRD = 1440000.0f;
static const float COVER_DIST_WEIGHT = 1.0f;
static const float COVER_VISIBILITY_WEIGHT = 1.0f;
static const float COVER_TYPE_WEIGHT = 2.0f;
static const float COVER_ANGLE_WEIGHT = 4.0f;
static const float COVER_PRIORITY_WEIGHT = 8.0f;
static const float COVER_PREFERRED_METRIC = 16.0f;

// set by an expression in the original; its terms are not known
float BETTER_THEN_NODE_BIAS = COVER_DIST_WEIGHT * 18.0f / COVER_MAX_DIST_SQRD;


static bool __fastcall Actor_Cover_IsWithinNodeAngle( const vec3_t pos, const pathnode_t *node, const pathnodeRange_t *range )
{
	vec2_t dir;
	float fAngle;

	dir[0] = pos[0] - node->constant.vOrigin[0];
	dir[1] = pos[1] - node->constant.vOrigin[1];
	fAngle = atan2( dir[1], dir[0] ) * ( 180.0f / M_PI );
	fAngle = AngleNormalize360( fAngle - node->constant.fAngle );

	if ( range->fAngleMin > range->fAngleMax )
	{
		if ( fAngle < range->fAngleMin && fAngle > range->fAngleMax )
		{
			return false;
		}
	}
	else
	{
		if ( fAngle < range->fAngleMin || fAngle > range->fAngleMax )
		{
			return false;
		}
	}

	return true;
}

static bool __fastcall Actor_Cover_NodeRangeValid( const vec3_t pos, const pathnode_t *node, const pathnodeRange_t *range )
{
	vec2_t dir;

	if ( Vec2DistanceSq( pos, node->constant.vOrigin ) < range->minSqDist )
	{
		return false;
	}

	if ( range->anyAngle )
	{
		dir[0] = pos[0] - node->constant.vOrigin[0];
		dir[1] = pos[1] - node->constant.vOrigin[1];
		return dir[0] * node->constant.forward[0] + dir[1] * node->constant.forward[1] >= 0.0f;
	}

	return Actor_Cover_IsWithinNodeAngle( pos, node, range );
}

static void __fastcall Actor_Cover_InitRange( pathnodeRange_t *rangeOut, const pathnode_t *node )
{
	switch ( node->constant.type )
	{
	case NODE_COVER_STAND:
		rangeOut->fAngleMin = 315.0f;
		rangeOut->fAngleMax = 45.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_COVER_CROUCH:
		rangeOut->fAngleMin = 315.0f;
		rangeOut->fAngleMax = 45.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_CONCEALMENT_STAND:
		rangeOut->fAngleMin = 315.0f;
		rangeOut->fAngleMax = 45.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_CONCEALMENT_CROUCH:
		rangeOut->fAngleMin = 315.0f;
		rangeOut->fAngleMax = 45.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_COVER_CROUCH_WINDOW:
		rangeOut->fAngleMin = 350.0f;
		rangeOut->fAngleMax = 10.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_COVER_PRONE:
		rangeOut->fAngleMin = 330.0f;
		rangeOut->fAngleMax = 30.0f;
		rangeOut->minSqDist = 640000.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_COVER_RIGHT:
	case NODE_COVER_WIDE_RIGHT:
		rangeOut->fAngleMin = 305.0f;
		rangeOut->fAngleMax = 30.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = false;
		break;

	case NODE_COVER_LEFT:
	case NODE_COVER_WIDE_LEFT:
		rangeOut->fAngleMin = 330.0f;
		rangeOut->fAngleMax = 55.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = false;
		break;

	case NODE_CONCEALMENT_PRONE:
		rangeOut->fAngleMin = 330.0f;
		rangeOut->fAngleMax = 30.0f;
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = true;
		break;

	case NODE_TURRET:
		TurretNode_GetAngles( node, &rangeOut->fAngleMin, &rangeOut->fAngleMax );
		rangeOut->minSqDist = 81225.0f;
		rangeOut->anyAngle = false;
		break;

	default:
		rangeOut->fAngleMin = 305.0f;
		rangeOut->fAngleMax = 55.0f;
		rangeOut->minSqDist = 0.0f;
		rangeOut->anyAngle = true;
		break;
	}
}

const qboolean __fastcall Actor_Cover_PickAttackScript( actor_t *self, const pathnode_t *node, unsigned char checkEnemyRange, scr_animscript_t **pAttackScriptFunc )
{
	scr_animscript_t *func;
	pathnodeRange_t range;
	sentient_t *enemy;
	sentient_info_t *pInfo;

	Actor_Cover_InitRange( &range, node );

	switch ( node->constant.type )
	{
	case NODE_COVER_STAND:
		func = &g_scr_data.anim.cover_stand;
		break;

	case NODE_COVER_CROUCH:
		func = &g_scr_data.anim.cover_crouch;
		break;

	case NODE_COVER_CROUCH_WINDOW:
		func = &g_scr_data.anim.cover_crouch;
		break;

	case NODE_COVER_PRONE:
		func = &g_scr_data.anim.cover_prone;
		break;

	case NODE_COVER_RIGHT:
		func = &g_scr_data.anim.cover_right;
		break;

	case NODE_COVER_LEFT:
		func = &g_scr_data.anim.cover_left;
		break;

	case NODE_COVER_WIDE_RIGHT:
		func = &g_scr_data.anim.cover_wide_right;
		break;

	case NODE_COVER_WIDE_LEFT:
		func = &g_scr_data.anim.cover_wide_left;
		break;

	case NODE_CONCEALMENT_STAND:
		func = &g_scr_data.anim.concealment_stand;
		break;

	case NODE_CONCEALMENT_CROUCH:
		func = &g_scr_data.anim.concealment_crouch;
		break;

	case NODE_CONCEALMENT_PRONE:
		func = &g_scr_data.anim.concealment_prone;
		break;

	case NODE_TURRET:
		func = &g_scr_data.anim.cover_crouch;
		break;

	default:
		if ( !Path_IsValidClaimNode( node ) )
		{
			*pAttackScriptFunc = NULL;
			return qfalse;
		}

		func = NULL;
		break;
	}

	enemy = self->sentient->enemy;

	if ( enemy )
	{
		if ( !( self->sentient->enemy->ent->flags & FL_NOTARGET ) && !self->sentient->enemy->bIgnoreMe )
		{
			pInfo = &self->sentientInfo[enemy - level.sentients];

			if ( pInfo->lastKnownPosTime > 0 && ( checkEnemyRange || Actor_CanSeeEnemy( self ) ) )
			{
				if ( checkEnemyRange && range.anyAngle
					&& ( !pInfo->VisCache.iLastVisTime || level.time - pInfo->VisCache.iLastVisTime >= 5000 ) )
				{
					range.anyAngle = false;
				}

				if ( !Actor_Cover_NodeRangeValid( enemy->ent->r.currentOrigin, node, &range )
					&& !Actor_Cover_NodeRangeValid( pInfo->vLastKnownPos, node, &range ) )
				{
					*pAttackScriptFunc = NULL;
					return qtrue;
				}
			}
		}
	}
	else if ( checkEnemyRange && self->pGrenade )
	{
		if ( !Actor_Cover_NodeRangeValid( self->pGrenade->grenade.predictLandPos, node, &range ) )
		{
			*pAttackScriptFunc = NULL;
			return qtrue;
		}
	}

	*pAttackScriptFunc = func;
	return *pAttackScriptFunc != NULL;
}

float __fastcall Actor_Cover_ScoreOnDistance( actor_t *self, const pathnode_t *node )
{
	return 1.0f - I_fclamp( Vec3DistanceSq( node->constant.vOrigin, self->ent->r.currentOrigin ), 0.0f, COVER_MAX_DIST_SQRD ) / COVER_MAX_DIST_SQRD;
}

float Actor_Cover_ScoreOnNodeAngle( actor_t *self, const pathnode_t *node )
{
	pathnodeRange_t range;
	vec2_t potentialThreat;
	bool hasPotentialThreat;
	vec3_t threatPos;

	hasPotentialThreat = Actor_GetPotentialThreat( &self->potentialThreat, potentialThreat );
	Actor_Cover_InitRange( &range, node );

	if ( self->sentient->enemy && ( Actor_CanSeeEnemy( self ) || !hasPotentialThreat ) )
	{
		if ( Actor_Cover_IsWithinNodeAngle( self->sentient->enemy->ent->r.currentOrigin, node, &range ) )
		{
			return 1.0f;
		}
	}
	else if ( hasPotentialThreat )
	{
		threatPos[0] = potentialThreat[0] + node->constant.vOrigin[0];
		threatPos[1] = potentialThreat[1] + node->constant.vOrigin[1];
		threatPos[2] = node->constant.vOrigin[2];
		if ( Actor_Cover_IsWithinNodeAngle( threatPos, node, &range ) )
		{
			return 1.0f;
		}
	}

	return 0.0f;
}

float __fastcall Actor_Cover_ScoreOnPriority( actor_t *self, const pathnode_t *node )
{
	if ( node->constant.spawnflags & PNF_PRIORITY )
	{
		return 1.0f;
	}

	return 0.0f;
}

float Actor_Cover_ScoreOnVisibility( actor_t *self, const pathnode_t *node )
{
	pathnode_t *pEnemyNode;

	if ( self->sentient->enemy )
	{
		pEnemyNode = Sentient_NearestNode( self->sentient->enemy );

		if ( pEnemyNode && !Path_ExpandedNodeVisible( node, pEnemyNode ) )
		{
			return 0.0f;
		}
	}

	return 1.0f;
}

float __fastcall Actor_Cover_ScoreOnCoverType( actor_t *self, const pathnode_t *node )
{
	if ( ( 1 << node->constant.type ) & ( ( 1 << NODE_CONCEALMENT_STAND ) | ( 1 << NODE_CONCEALMENT_CROUCH ) | ( 1 << NODE_CONCEALMENT_PRONE ) ) )
	{
		return 0.0f;
	}

	return 1.0f;
}

float __fastcall Actor_Cover_GetNodeMetric( actor_t *self, const pathnode_t *node )
{
	float weight;

	weight = Actor_Cover_ScoreOnDistance( self, node ) * COVER_DIST_WEIGHT;
	weight += Actor_Cover_ScoreOnVisibility( self, node ) * COVER_VISIBILITY_WEIGHT;
	weight += Actor_Cover_ScoreOnCoverType( self, node ) * COVER_TYPE_WEIGHT;
	weight += Actor_Cover_ScoreOnNodeAngle( self, node ) * COVER_ANGLE_WEIGHT;
	weight += Actor_Cover_ScoreOnPriority( self, node ) * COVER_PRIORITY_WEIGHT;
	return weight;
}

bool __fastcall Actor_Cover_IsValidReacquire( actor_t *self, const pathnode_t *node )
{
	pathnode_t *pEnemyNode;

	if ( !Path_CanClaimNode( node, self->sentient ) )
	{
		return false;
	}

	pEnemyNode = Sentient_NearestNode( self->sentient->enemy );
	return !pEnemyNode || Path_ExpandedNodeVisible( node, pEnemyNode );
}

bool __fastcall Actor_Cover_IsValidCoverDir( actor_t *self, const pathnode_t *node )
{
	vec2_t enemyDir;
	vec2_t selfDir;
	sentient_t *enemy;

	enemy = self->sentient->enemy;

	if ( enemy )
	{
		Vector2Subtract( enemy->ent->r.currentOrigin, node->constant.vOrigin, enemyDir );

		if ( enemyDir[0] * node->constant.forward[0] + enemyDir[1] * node->constant.forward[1] < 0.0f )
		{
			return false;
		}

		Vector2Subtract( self->ent->r.currentOrigin, node->constant.vOrigin, selfDir );
		return enemyDir[0] * selfDir[0] + enemyDir[1] * selfDir[1] <= 0.0f || Vec2LengthSq( enemyDir ) >= Vec2LengthSq( selfDir );
	}

	return true;
}

bool __fastcall Actor_Cover_IsValidCover( actor_t *self, const pathnode_t *node )
{
	scr_animscript_t *pAttackScriptFunc;

	if ( !Path_CanClaimNode( node, self->sentient ) )
	{
		return false;
	}

	if ( !Actor_Cover_IsValidCoverDir( self, node ) )
	{
		return false;
	}

	if ( Actor_Cover_PickAttackScript( self, node, qtrue, &pAttackScriptFunc ) && !pAttackScriptFunc )
	{
		return false;
	}

	return true;
}

pathnode_t *__fastcall Actor_Cover_FindCoverFromPoint( actor_t *self, const float *vPoint, float fMinSafeDist )
{
	pathsort_t nodes[256];
	int iNodeCount;
	int i;
	pathnode_t *node;
	float metric;
	float bestMetric;
	pathnode_t *bestNode;
	float fDistSqrd;
	float fMinSafeDistSqrd;

	iNodeCount = Path_NodesInCylinder( self->ent->r.currentOrigin, COVER_SEARCH_RADIUS, COVER_SEARCH_HEIGHT, nodes, ARRAY_COUNT( nodes ), NODE_MASK_COVER );
	bestMetric = 0.0f;
	bestNode = NULL;
	fMinSafeDistSqrd = fMinSafeDist * fMinSafeDist;

	for ( i = 0; i < iNodeCount; i++ )
	{
		node = nodes[i].node;
		fDistSqrd = Vec2DistanceSq( node->constant.vOrigin, vPoint );

		if ( fDistSqrd <= fMinSafeDistSqrd && G_CanRadiusDamageFromPos( self->ent, node->constant.vOrigin, vPoint, fMinSafeDist, qfalse ) )
		{
			continue;
		}

		if ( !Actor_Cover_IsValidCover( self, node ) )
		{
			continue;
		}

		metric = Actor_Cover_GetNodeMetric( self, node );

		if ( metric <= bestMetric )
		{
			continue;
		}

		bestMetric = metric;
		bestNode = node;
	}

	return bestNode;
}

qboolean isNodeInRegion( pathnode_t *node, gentity_t *volume )
{
	return SV_EntityContact( node->constant.vOrigin, node->constant.vOrigin, volume );
}

// Original name unknown.
bool __fastcall Actor_Cover_CanUseEnemyGoal( actor_t *self, qboolean hadPath )
{
	if ( self->sentient->enemy && Actor_PointAtGoal( self->ent->r.currentOrigin, &self->codeGoal ) )
	{
		return Actor_CanSeeEnemyExtended( self, !hadPath );
	}

	return false;
}

static int Actor_Cover_FindBestCoverListInList( actor_t *self, pathnode_t *ignoreNode, pathnode_t *preferNode, pathsort_t *nodes, int iNodeCount, gentity_t *volume, float minimumMetric )
{
	int i;
	pathnode_t *node;

	i = 0;

	while ( i < iNodeCount )
	{
		node = nodes[i].node;

		if ( node == ignoreNode )
			goto drop;

		if ( !Actor_Cover_IsValidCover( self, node ) )
			goto drop;

		if ( volume && !isNodeInRegion( node, volume ) )
			goto drop;

		if ( node == preferNode )
		{
			nodes[i].metric = COVER_PREFERRED_METRIC;
		}
		else
		{
			nodes[i].metric = Actor_Cover_GetNodeMetric( self, node );

			if ( nodes[i].metric < minimumMetric )
				goto drop;
		}

		i++;
		continue;

drop:
		iNodeCount--;
		nodes[i] = nodes[iNodeCount];
	}

	return iNodeCount;
}


pathnode_t *__fastcall Actor_Cover_FindBestCover( actor_t *self, pathnode_t *ignoreNode, pathnode_t *preferNode, pathnode_t *betterThenNode )
{
	pathnode_t *nodes[1];

	if ( !Actor_Cover_FindBestCoverList( self, ignoreNode, preferNode, betterThenNode, nodes, ARRAY_COUNT( nodes ) ) )
	{
		return NULL;
	}

	return nodes[0];
}

int compare_node_sort( const void *pe1, const void *pe2 )
{
	const float delta = ( (const pathsort_t *)pe1 )->metric - ( (const pathsort_t *)pe2 )->metric;

	if ( delta < 0.0f )
	{
		return -1;
	}

	if ( delta > 0.0f )
	{
		return 1;
	}

	return 0;
}

int __fastcall Actor_Cover_FindBestCoverList( actor_t *self, pathnode_t *ignoreNode, pathnode_t *preferNode, pathnode_t *betterThenNode, pathnode_t **bestNodes, int bestNodesInList )
{
	pathsort_t nodes[256];
	int iNodeCount;
	float minimumMetric;
	int cutoffPoint;
	int numBestNodes;

	minimumMetric = 0.0f;

	if ( betterThenNode && Actor_Cover_IsValidCover( self, betterThenNode )
		&& Actor_PointAtGoal( betterThenNode->constant.vOrigin, &self->codeGoal ) )
	{
		minimumMetric = Actor_Cover_GetNodeMetric( self, betterThenNode ) + BETTER_THEN_NODE_BIAS;
	}

	iNodeCount = Path_NodesInCylinder( self->codeGoal.pos, self->codeGoal.radius, self->codeGoal.height, nodes, ARRAY_COUNT( nodes ), NODE_MASK_COVER );
	iNodeCount = Actor_Cover_FindBestCoverListInList( self, ignoreNode, preferNode, nodes, iNodeCount, self->codeGoal.volume, minimumMetric );
	qsort( nodes, iNodeCount, sizeof( nodes[0] ), compare_node_sort );
	cutoffPoint = 0;

	if ( iNodeCount > bestNodesInList )
	{
		cutoffPoint = iNodeCount - bestNodesInList;
	}

	numBestNodes = 0;

	while ( cutoffPoint < iNodeCount )
	{
		bestNodes[numBestNodes] = nodes[cutoffPoint].node;
		numBestNodes++;
		cutoffPoint++;
	}

	return numBestNodes;
}

void __fastcall Actor_Cover_FindCoverNode( actor_t *self )
{
	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		self->iPotentialCoverNodeCount = 0;
		return;
	}

	VectorCopy( self->ent->r.currentOrigin, self->vRefPos );
	self->iPotentialCoverNodeCount = Actor_Cover_FindBestCoverList( self, NULL, NULL, NULL,
		self->pPotentialCoverNode, ARRAY_COUNT( self->pPotentialCoverNode ) );
}

pathnode_t *__fastcall Actor_Cover_GetCoverNode( actor_t *self )
{
	if ( !self->sentient->enemy || self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		self->iPotentialCoverNodeCount = 0;
		return NULL;
	}

	if ( !self->iPotentialCoverNodeCount )
	{
		return NULL;
	}

	if ( !Actor_HasPath( self ) && level.time < self->iTeamMoveWaitTime )
	{
		self->iPotentialCoverNodeCount = 0;
		return NULL;
	}

	self->iPotentialCoverNodeCount--;
	return self->pPotentialCoverNode[self->iPotentialCoverNodeCount];
}

bool __fastcall Actor_Cover_UseCoverNode( actor_t *self, pathnode_t *node )
{
	if ( self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED && self->eState[self->iSimulatedStateLevel] != AIS_TURRET )
	{
		return false;
	}

	if ( !Actor_Cover_IsValidCover( self, node ) )
	{
		return false;
	}

	Sentient_ClaimNode( self->sentient, node );
	self->iPotentialCoverNodeCount = 0;

	if ( self->eState[self->iSimulatedStateLevel] != AIS_EXPOSED )
	{
		Actor_SetState( self, AIS_EXPOSED );
	}

	Actor_SetSubState( self, STATE_EXPOSED_COMBAT );
	return true;
}

void __fastcall Actor_DebugDrawNodesInVolume( actor_t *self )
{
	pathsort_t nodes[512];
	pathnode_t *node;
	gentity_t *volume;
	int nodeCount;
	int nodeIndex;
	vec3_t viewPos;

	CL_GetViewPos( viewPos );
	volume = self->codeGoal.volume;
	nodeCount = Path_NodesInCylinder( self->codeGoal.pos, self->codeGoal.radius, self->codeGoal.height, nodes, ARRAY_COUNT( nodes ), NODE_MASK_COVER );

	for ( nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++ )
	{
		node = nodes[nodeIndex].node;

		if ( isNodeInRegion( node, volume ) )
		{
			Path_DrawDebugNode( viewPos, node );
		}
	}
}
