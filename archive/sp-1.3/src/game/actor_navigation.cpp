#include "g_local.h"
#include "../qcommon/qcommon.h"

extern gentity_t *SV_GentityNum( int num );
extern int SV_SightTraceToEntity( const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int entityNum, int contentmask );

#define PATH_MASK_DEFAULT 0x820011
#define PATH_MASK_BODY ( PATH_MASK_DEFAULT | CONTENTS_BODY )

#define PATH_FLAG_COMPLETE_LOOKAHEAD 0x001
#define PATH_FLAG_LOOKAHEAD_INCREASED 0x002
#define PATH_FLAG_NEEDS_REEVAL 0x004
#define PATH_FLAG_ALLOW_NEGOTIATION 0x010
#define PATH_FLAG_TRIMMED 0x020
#define PATH_FLAG_ATTEMPTED_COMPLETE 0x040
#define PATH_FLAG_RESET_LOOKAHEAD 0x080
#define PATH_FLAG_FORWARD_LOOKAHEAD 0x100

static const vec3_t PREDICTION_TRACE_MIN = { -15.0f, -15.0f, 0.0f };
static const vec3_t PREDICTION_TRACE_MAX = { 15.0f, 15.0f, 72.0f };

static float __fastcall Path_GetPathDir( float *delta, const float *vFrom, const float *vTo )
{
	float fDist;

	delta[0] = vTo[0] - vFrom[0];
	delta[1] = vTo[1] - vFrom[1];
	fDist = sqrtf( delta[0] * delta[0] + delta[1] * delta[1] );
	Vec2Scale( delta, 1.0f / fDist, delta );
	return fDist;
}

void __fastcall Path_AddTrimmedAmount( path_t *pPath, const float *vStartPos )
{
	int i;
	float closestDist;
	float closestAmount;
	float amount;
	float height;
	vec2_t vEndDelta;
	pathpoint_t *pt;

	i = pPath->wPathLen - 1;
	if ( i <= pPath->wNegotiationStartNode )
		return;

	closestDist = Vec2Distance( pPath->pts[i - 1].vOrigPoint, vStartPos );
	amount = 0.0f;
	closestAmount = 0.0f;

	do
	{
		vec2_t vDelta;
		float dist;

		pt = &pPath->pts[i];
		Vector2Subtract( pt->vOrigPoint, vStartPos, vDelta );
		dist = Vec2Length( vDelta );
		if ( dist <= closestDist )
		{
			closestDist = dist;
			closestAmount = amount;
		}
		i++;
		if ( i >= pPath->wOrigPathLen )
			break;
		height = I_fabs( vDelta[1] * pt->fDir2D[0] - vDelta[0] * pt->fDir2D[1] );
		amount += height * pt->fOrigLength;
	} while ( amount <= 32768.0f );

	pt = &pPath->pts[pPath->wPathLen - 2];
	Vector2Subtract( pt->vOrigPoint, vStartPos, vEndDelta );
	height = I_fabs( vEndDelta[1] * pt->fDir2D[0] - vEndDelta[0] * pt->fDir2D[1] );
	closestAmount += ( pt->fOrigLength - pPath->fCurrLength ) * height;
	pPath->fLookaheadAmount += closestAmount;
}

static void __fastcall Path_SubtractTrimmedAmount( path_t *pPath, const float *vStartPos )
{
	int i;
	pathpoint_t *pt;
	float amount;
	vec2_t vDelta;

	if ( pPath->wPathLen == pPath->wOrigPathLen )
		return;

	pt = &pPath->pts[pPath->wPathLen - 2];
	Vector2Subtract( pt->vOrigPoint, vStartPos, vDelta );
	amount = I_fabs( vDelta[1] * pt->fDir2D[0] - vDelta[0] * pt->fDir2D[1] );
	amount = ( amount * ( pt->fOrigLength - pPath->fCurrLength ) );

	for ( i = pPath->wPathLen - 1; i < pPath->wOrigPathLen - 1; i++ )
	{
		pt = &pPath->pts[i];
		Vector2Subtract( pt->vOrigPoint, vStartPos, vDelta );
		amount += I_fabs( vDelta[1] * pt->fDir2D[0] - vDelta[0] * pt->fDir2D[1] ) * pt->fOrigLength;
	}

	pPath->fLookaheadAmount -= amount;
	if ( pPath->fLookaheadAmount < 64.0f )
		pPath->fLookaheadAmount = 64.0f;
}

static void __fastcall Path_SetLookaheadToStart( path_t *pPath, const float *vStartPos, qboolean bTrimAmount )
{
	float fLength;

	VectorSubtract( pPath->vCurrPoint, vStartPos, pPath->lookaheadDir );
	fLength = Vec2Normalize( pPath->lookaheadDir );
	pPath->fLookaheadDist = fLength;
	pPath->lookaheadDir[2] = fLength != 0.0f ? pPath->lookaheadDir[2] / fLength : 0.0f;
	pPath->fLookaheadDistToNextNode = 0.0f;
	pPath->lookaheadNextNode = pPath->wPathLen - 1;
	Path_UpdateLookahead( pPath, vStartPos, qfalse, bTrimAmount );
}

static void __fastcall Path_TransferLookahead( path_t *pPath, const float *vStartPos )
{
	float prevDot;
	float dot;
	vec2_t offset;
	float height;
	float totalArea;
	int i;
	float amount;
	float bestForwardDot;
	float forwardDot;
	float closestTotalArea;
	vec2_t vDir;
	vec2_t vStartDir;
	float fLength;
	qboolean bAtStart;

	if ( pPath->fLookaheadDist == 0.0f )
	{
		Path_SetLookaheadToStart( pPath, vStartPos, qfalse );
		return;
	}

	totalArea = 0.0f;
	amount = pPath->fLookaheadAmount;
	Vector2Copy( pPath->lookaheadDir, vDir );

	Vector2Subtract( pPath->vCurrPoint, vStartPos, vStartDir );
	fLength = Vec2Normalize( vStartDir );
	closestTotalArea = 0.0f;
	i = pPath->wPathLen - 2;
	bAtStart = qtrue;

	prevDot = ( vDir[0] * vStartDir[1] - vDir[1] * vStartDir[0] ) * fLength;
	bestForwardDot = Dot2Product( vDir, vStartDir );

	if ( i >= pPath->wNegotiationStartNode )
	{
	while ( i >= pPath->wNegotiationStartNode )
	{
		pathpoint_t *pt = &pPath->pts[i];
		qboolean bInFront;
		Vector2Subtract( pt->vOrigPoint, vStartPos, offset );
		fLength = !bAtStart ? pt->fOrigLength : pPath->fCurrLength;

		height = pt->fDir2D[0] * offset[1] - pt->fDir2D[1] * offset[0];
		bInFront = ( ( pt->fDir2D[0] * vDir[1] - pt->fDir2D[1] * vDir[0] ) * height ) > 0.0f;
		height = fabsf( height );
		dot = vDir[0] * offset[1] - vDir[1] * offset[0];

		if ( bInFront && dot * prevDot < 0.0f )
		{
			Path_UpdateLookahead( pPath, vStartPos, qfalse, qtrue );
			return;
		}

		totalArea += height * fLength;
		if ( totalArea >= amount )
		{
			float dist = ( totalArea - amount ) / height;
			vec3_t vPoint;

			vPoint[0] = pt->vOrigPoint[0] - pt->fDir2D[0] * dist;
			vPoint[1] = pt->vOrigPoint[1] - pt->fDir2D[1] * dist;
			Vector2Subtract( vPoint, vStartPos, offset );
			Vec2Normalize( offset );
			forwardDot = Dot2Product( vDir, offset );
			if ( bestForwardDot > forwardDot )
			{
				Path_SetLookaheadToStart( pPath, vStartPos, qtrue );
				if ( !( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED ) && pPath->fLookaheadAmount > closestTotalArea )
				{
					if ( closestTotalArea < 64.0f )
						closestTotalArea = 64.0f;
					pPath->fLookaheadAmount = closestTotalArea;
				}
				return;
			}
			Path_SetLookaheadToStart( pPath, vStartPos, qfalse );
			return;
		}

		prevDot = dot;
		Vec2Normalize( offset );
		forwardDot = Dot2Product( vDir, offset );
		if ( forwardDot >= bestForwardDot )
		{
			bestForwardDot = forwardDot;
			closestTotalArea = totalArea;
		}
		i--;
		bAtStart = qfalse;
	}

	if ( closestTotalArea != totalArea )
	{
		Path_SetLookaheadToStart( pPath, vStartPos, qtrue );
		if ( !( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED ) && pPath->fLookaheadAmount > closestTotalArea )
		{
			if ( closestTotalArea < 64.0f )
				closestTotalArea = 64.0f;
			pPath->fLookaheadAmount = closestTotalArea;
		}
		return;
	}
	}

	Path_SetLookaheadToStart( pPath, vStartPos, qfalse );
}

static qboolean __fastcall Path_GeneratePath( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, pathnode_t *pNodeFrom, pathnode_t *pNodeTo, qboolean bIncludeGoalPos, qboolean bAllowNegotiationLinks )
{
	int i;
	int iTotal;
	pathnode_t *pNode;
	pathnode_t *pPrevNode;
	pathnode_t *pPrevPrevNode;
	int negotiationStartNode;
	int bResetLookahead;
	int excess;

	Path_AddTrimmedAmount( pPath, vStartPos );

	iTotal = 0;
	pNode = pNodeTo;
	if ( bIncludeGoalPos )
	{
		VectorCopy( vGoalPos, pPath->pts[0].vOrigPoint );
		if ( !Vector2Compare( vGoalPos, pNodeTo->constant.vOrigin ) )
		{
			pPath->pts[0].iNodeNum = -1;
			iTotal = 1;
		}
		else
		{
			pPath->pts[0].iNodeNum = Path_ConvertNodeToIndex( pNodeTo );
		}
	}
	else
	{
		VectorCopy( pNodeTo->constant.vOrigin, pPath->pts[0].vOrigPoint );
		pPath->pts[0].iNodeNum = Path_ConvertNodeToIndex( pNodeTo );
	}

	bResetLookahead = pPath->flags & PATH_FLAG_RESET_LOOKAHEAD;
	pPath->flags = 0;

	if ( !pPath->wPathLen
		|| !VectorCompare( pPath->pts[0].vOrigPoint, pPath->vFinalGoal ) )
	{
		if ( !Vector2Compare( pPath->pts[0].vOrigPoint, pPath->vFinalGoal ) )
			pPath->iPathEndTime = 0;
		VectorCopy( pPath->pts[0].vOrigPoint, pPath->vFinalGoal );
	}

	Path_Clear( pPath );
	pPath->wDodgeCount = 0;
	negotiationStartNode = 0;

	if ( pNodeTo )
	{
		for ( pPrevNode = pNode->transient.pParent; ; pPrevNode = pPrevPrevNode )
		{
			iTotal++;
			if ( pNode == pNodeFrom )
				break;
			if ( pPrevNode->constant.type == NODE_NEGOTIATION_BEGIN
				&& pNode->constant.type == NODE_NEGOTIATION_END
				&& pPrevNode->constant.target == pNode->constant.targetname )
			{
				if ( !bAllowNegotiationLinks )
					return qfalse;
				negotiationStartNode = iTotal;
			}
			pPrevPrevNode = pPrevNode->transient.pParent;
			pPrevNode->transient.pParent = pNode;
			pNode = pPrevNode;
		}
	}

	excess = iTotal - 32;
	if ( excess > 0 )
	{
		pPath->flags |= PATH_FLAG_NEEDS_REEVAL;
		iTotal = 32;
		negotiationStartNode -= excess;
		if ( negotiationStartNode < 0 )
			negotiationStartNode = 0;
	}

	for ( i = iTotal - 1, pNode = pNodeFrom; i > 0; i--, pNode = pNode->transient.pParent )
	{
		VectorCopy( pNode->constant.vOrigin, pPath->pts[i].vOrigPoint );
		pPath->pts[i].iNodeNum = Path_ConvertNodeToIndex( pNode );
	}

	if ( excess > 0 )
	{
		VectorCopy( pNode->constant.vOrigin, pPath->pts[0].vOrigPoint );
		pPath->pts[0].iNodeNum = Path_ConvertNodeToIndex( pNode );
	}

	pPath->wNegotiationStartNode = (short)negotiationStartNode;
	pPath->pts[iTotal - 1].fOrigLength = 0.0f;
	pPath->pts[iTotal - 1].fDir2D[0] = 0.0f;
	pPath->pts[iTotal - 1].fDir2D[1] = 0.0f;
	VectorCopy( pPath->pts[iTotal - 1].vOrigPoint, pPath->vCurrPoint );

	for ( i = 0; i < iTotal - 1; i++ )
	{
		pPath->pts[i].fOrigLength = Path_GetPathDir( pPath->pts[i].fDir2D, pPath->pts[i + 1].vOrigPoint, pPath->pts[i].vOrigPoint );
	}

	pPath->fCurrLength = ( iTotal > 1 ) ? pPath->pts[iTotal - 2].fOrigLength : 0.0f;

	pPath->wPathLen = (short)iTotal;
	pPath->wOrigPathLen = (short)iTotal;

	if ( bAllowNegotiationLinks )
		pPath->flags |= PATH_FLAG_ALLOW_NEGOTIATION;

	pPath->eTeam = eTeam;
	pPath->iPathTime = level.time;

	if ( pPath->fLookaheadAmount != 0.0f )
	{
		if ( bResetLookahead )
		{
			pPath->fLookaheadAmount = 32768.0f;
			VectorClear( pPath->lookaheadDir );
			Path_UpdateLookahead( pPath, vStartPos, qfalse, qfalse );
		}
		else
		{
			Path_TransferLookahead( pPath, vStartPos );
		}
	}

	return qtrue;
}

template<typename CustomSearchInfo>
static qboolean Path_AStarAlgorithm( path_t *pPath, team_t eTeam, const float *vStartPos, pathnode_t *pNodeFrom, const float *vGoalPos, qboolean bIncludeGoalPos, qboolean bAllowNegotiationLinks, CustomSearchInfo &info )
{
	pathnode_t TopParent;
	pathnode_t *pCurrent;
	pathnode_t *pSuccessor;
	pathnode_t *pInsert;
	int i;
	float fCost;
	float fApproxTotalCost;

	level.iSearchFrame++;
	pNodeFrom->transient.iSearchFrame = level.iSearchFrame;
	pNodeFrom->transient.pParent = &TopParent;
	pNodeFrom->transient.pNextOpen = NULL;
	pNodeFrom->transient.pPrevOpen = &TopParent;
	pNodeFrom->transient.fCost = 0.0f;
	TopParent.transient.pNextOpen = pNodeFrom;

	while ( TopParent.transient.pNextOpen )
	{
		pCurrent = TopParent.transient.pNextOpen;
		if ( info.IsGoal( pCurrent, vGoalPos ) )
		{
			if ( !pPath )
				return qtrue;
			return Path_GeneratePath( pPath, eTeam, vStartPos, vGoalPos, pNodeFrom, pCurrent, bIncludeGoalPos, bAllowNegotiationLinks );
		}

		TopParent.transient.pNextOpen = pCurrent->transient.pNextOpen;
		if ( TopParent.transient.pNextOpen )
			TopParent.transient.pNextOpen->transient.pPrevOpen = &TopParent;

		for ( i = 0; i < pCurrent->dynamic.wLinkCount; i++ )
		{
			if ( pCurrent->constant.Links[i].ubBadPlaceCount[eTeam] )
				continue;

			pSuccessor = Path_ConvertIndexToNode( pCurrent->constant.Links[i].nodeNum );
			if ( info.IgnoreNode( pSuccessor ) )
				continue;

			if ( pSuccessor->transient.iSearchFrame == level.iSearchFrame )
			{
				fCost = pCurrent->transient.fCost + info.GetCostFactor( pSuccessor ) * pCurrent->constant.Links[i].fDist;
				if ( pSuccessor->transient.fCost <= fCost )
					continue;
				if ( pSuccessor->transient.pPrevOpen )
				{
					pSuccessor->transient.pPrevOpen->transient.pNextOpen = pSuccessor->transient.pNextOpen;
					if ( pSuccessor->transient.pNextOpen )
						pSuccessor->transient.pNextOpen->transient.pPrevOpen = pSuccessor->transient.pPrevOpen;
				}
			}
			else
			{
				pSuccessor->transient.iSearchFrame = level.iSearchFrame;
				pSuccessor->transient.fHeuristic = info.EvaluateHeuristic( pSuccessor, vGoalPos );
				fCost = pCurrent->transient.fCost + info.GetCostFactor( pSuccessor ) * pCurrent->constant.Links[i].fDist;
			}

			pSuccessor->transient.pParent = pCurrent;
			pSuccessor->transient.fCost = fCost;
			fApproxTotalCost = fCost + pSuccessor->transient.fHeuristic;

			pInsert = &TopParent;
			while ( pInsert->transient.pNextOpen )
			{
				pathnode_t *pNext = pInsert->transient.pNextOpen;
				if ( pNext->transient.fHeuristic + pNext->transient.fCost >= fApproxTotalCost )
					break;
				pInsert = pNext;
			}

			pSuccessor->transient.pPrevOpen = pInsert;
			pSuccessor->transient.pNextOpen = pInsert->transient.pNextOpen;
			pInsert->transient.pNextOpen = pSuccessor;
			if ( pSuccessor->transient.pNextOpen )
				pSuccessor->transient.pNextOpen->transient.pPrevOpen = pSuccessor;
		}

		pCurrent->transient.pPrevOpen = NULL;
	}

	return qfalse;
}

struct CustomSearchInfo_FindCloseNode
{
	vec3_t goalPos;
	pathnode_t *closestNode;
	float closestDistSq;

	bool IsGoal( pathnode_t *pCurrent, const float *vGoalPos )
	{
		return false;
	}

	float EvaluateHeuristic( pathnode_t *pSuccessor, const float *vGoalPos )
	{
		return Vec2Distance( pSuccessor->constant.vOrigin, vGoalPos );
	}

	bool IgnoreNode( pathnode_t *pNode )
	{
		float distSq = Vec2DistanceSq( pNode->constant.vOrigin, goalPos );
		if ( distSq >= closestDistSq )
			return true;
		float dz = pNode->constant.vOrigin[2] - goalPos[2];
		if ( dz * dz > 6400.0f )
			return true;
		closestDistSq = distSq;
		closestNode = pNode;
		return false;
	}

	float GetCostFactor( pathnode_t *pSuccessor )
	{
		return 1.0f;
	}
};

pathnode_t *__fastcall Path_FindCloseNode( team_t eTeam, pathnode_t *pNodeFrom, const float *vGoalPos, qboolean bAllowNegotiationLinks )
{
	CustomSearchInfo_FindCloseNode info;

	VectorCopy( vGoalPos, info.goalPos );
	info.closestNode = pNodeFrom;
	info.closestDistSq = Vec2DistanceSq( pNodeFrom->constant.vOrigin, vGoalPos );
	Path_AStarAlgorithm( NULL, eTeam, NULL, pNodeFrom, vGoalPos, qfalse, bAllowNegotiationLinks, info );
	return info.closestNode;
}

struct CustomSearchInfo_FindPath
{
	pathnode_t *m_pNodeTo;

	bool IsGoal( pathnode_t *pCurrent, const float *vGoalPos )
	{
		if ( pCurrent == m_pNodeTo )
			return true;
		return false;
	}

	float EvaluateHeuristic( pathnode_t *pSuccessor, const float *vGoalPos )
	{
		return Vec2Distance( pSuccessor->constant.vOrigin, vGoalPos );
	}

	bool IgnoreNode( pathnode_t *pNode )
	{
		return false;
	}

	float GetCostFactor( pathnode_t *pSuccessor )
	{
		return 1.0f;
	}
};

const qboolean __fastcall Path_FindPath( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;
	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;
	return Path_FindPathFromTo( pPath, eTeam, pNodeFrom, vStartPos, pNodeTo, vGoalPos, bAllowNegotiationLinks );
}

const qboolean __fastcall Path_FindPathFrom( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vGoalPos, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;
	return Path_FindPathFromTo( pPath, eTeam, pNodeFrom, vStartPos, pNodeTo, vGoalPos, bAllowNegotiationLinks );
}

const qboolean __fastcall Path_FindPathFromTo( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, pathnode_t *pNodeTo, const float *vGoalPos, qboolean bAllowNegotiationLinks )
{
	CustomSearchInfo_FindPath info;

	info.m_pNodeTo = pNodeTo;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qtrue, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathWithWidth
{
	pathnode_t *m_pNodeTo;
	float width;
	float perp[2];

	bool IsGoal( pathnode_t *pCurrent, const float *vGoalPos )
	{
		if ( pCurrent == m_pNodeTo )
			return true;
		return false;
	}

	float EvaluateHeuristic( pathnode_t *pSuccessor, const float *vGoalPos )
	{
		vec2_t vDelta;
		float costFactor;

		Vector2Subtract( pSuccessor->constant.vOrigin, vGoalPos, vDelta );
		costFactor = expf( fabsf( Dot2Product( perp, vDelta ) - width ) * 0.0069077f );
		pSuccessor->transient.costFactor = costFactor;
		return Vec2Length( vDelta ) * costFactor;
	}

	bool IgnoreNode( pathnode_t *pNode )
	{
		return false;
	}

	float GetCostFactor( pathnode_t *pSuccessor )
	{
		return pSuccessor->transient.costFactor;
	}
};

const qboolean __fastcall Path_FindPathWithWidth( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, qboolean bAllowNegotiationLinks, float width, float *perp )
{
	pathnode_t *pNodeFrom;
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;
	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;
	return Path_FindPathFromToWithWidth( pPath, eTeam, pNodeFrom, vStartPos, pNodeTo, vGoalPos, bAllowNegotiationLinks, width, perp );
}

const qboolean __fastcall Path_FindPathFromToWithWidth( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, pathnode_t *pNodeTo, const float *vGoalPos, qboolean bAllowNegotiationLinks, float width, float *perp )
{
	CustomSearchInfo_FindPathWithWidth info;

	info.m_pNodeTo = pNodeTo;
	info.width = width;
	info.perp[0] = perp[0];
	info.perp[1] = perp[1];
	pNodeFrom->transient.costFactor = 0.0f;

	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qtrue, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathNotCrossPlanes : CustomSearchInfo_FindPath
{
	int m_iPlaneCount;
	vec2_t *m_vNormal;
	float *m_fDist;

	bool IgnoreNode( pathnode_t *pNode )
	{
		int i;
		for ( i = 0; i < m_iPlaneCount; i++ )
		{
			if ( Dot2Product( m_vNormal[i], pNode->constant.vOrigin ) > m_fDist[i] )
				return true;
		}
		return false;
	}
};

const qboolean __fastcall Path_FindPathNotCrossPlanes( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;
	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;
	return Path_FindPathFromToNotCrossPlanes( pPath, eTeam, pNodeFrom, vStartPos, pNodeTo, vGoalPos, vNormal, fDist, iPlaneCount, bAllowNegotiationLinks );
}

const qboolean __fastcall Path_FindPathFromNotCrossPlanes( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vGoalPos, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;
	return Path_FindPathFromToNotCrossPlanes( pPath, eTeam, pNodeFrom, vStartPos, pNodeTo, vGoalPos, vNormal, fDist, iPlaneCount, bAllowNegotiationLinks );
}

const qboolean __fastcall Path_FindPathFromToNotCrossPlanes( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, pathnode_t *pNodeTo, const float *vGoalPos, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	CustomSearchInfo_FindPathNotCrossPlanes info;

	info.m_pNodeTo = pNodeTo;
	info.m_iPlaneCount = iPlaneCount;
	info.m_vNormal = vNormal;
	info.m_fDist = fDist;

	if ( info.IgnoreNode( pNodeFrom ) || info.IgnoreNode( pNodeTo ) )
		return qfalse;

	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qtrue, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathAway
{
	vec2_t m_vAwayFromPos;
	float m_fDistAway;
	float m_fDistAwaySqrd;
	float m_fInitialDistAwaySq;
	float m_fBestScore;
	pathnode_t *m_pBestNode;

	CustomSearchInfo_FindPathAway()
	{
		m_fBestScore = -1.0f;
		m_pBestNode = NULL;
	}

	bool IsGoal( pathnode_t *pCurrent, const float *vGoalPos )
	{
		float distSq = Vec2DistanceSq( m_vAwayFromPos, pCurrent->constant.vOrigin );
		if ( distSq >= m_fDistAwaySqrd )
			return true;
		if ( distSq > m_fBestScore )
		{
			m_fBestScore = distSq;
			m_pBestNode = pCurrent;
		}
		return false;
	}

	float EvaluateHeuristic( pathnode_t *pSuccessor, const float *vGoalPos )
	{
		return m_fDistAway - Vec2Distance( m_vAwayFromPos, pSuccessor->constant.vOrigin );
	}

	bool IgnoreNode( pathnode_t *pNode )
	{
		return false;
	}

	float GetCostFactor( pathnode_t *pSuccessor )
	{
		return 1.0f;
	}
};

const qboolean __fastcall Path_FindPathAway( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vAwayFromPos, float fDistAway, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;
	return Path_FindPathFromAway( pPath, eTeam, pNodeFrom, vStartPos, vAwayFromPos, fDistAway, bAllowNegotiationLinks );
}

const qboolean __fastcall Path_FindPathFromAway( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vAwayFromPos, float fDistAway, qboolean bAllowNegotiationLinks )
{
	CustomSearchInfo_FindPathAway info;

	info.m_vAwayFromPos[0] = vAwayFromPos[0];
	info.m_vAwayFromPos[1] = vAwayFromPos[1];
	info.m_fDistAway = fDistAway;
	info.m_fDistAwaySqrd = fDistAway * fDistAway;
	info.m_fInitialDistAwaySq = Vec2DistanceSq( vStartPos, vAwayFromPos );

	if ( Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, NULL, qfalse, bAllowNegotiationLinks, info ) )
		return qtrue;

	if ( info.m_pBestNode == pNodeFrom )
		return qfalse;
	if ( !pPath )
		return qtrue;
	return Path_GeneratePath( pPath, eTeam, vStartPos, NULL, pNodeFrom, info.m_pBestNode, qfalse, bAllowNegotiationLinks );
}

struct CustomSearchInfo_FindPathAwayNotCrossPlanes : CustomSearchInfo_FindPathAway
{
	int m_iPlaneCount;
	vec2_t *m_vNormal;
	float *m_fDist;

	bool IgnoreNode( pathnode_t *pNode )
	{
		int i;
		for ( i = 0; i < m_iPlaneCount; i++ )
		{
			if ( Dot2Product( m_vNormal[i], pNode->constant.vOrigin ) > m_fDist[i] )
				return true;
		}
		return false;
	}
};

const qboolean __fastcall Path_FindPathAwayNotCrossPlanes( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vAwayFromPos, float fDistAway, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathsort_t nodes[64];
	int nodeCount;

	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;
	return Path_FindPathFromAwayNotCrossPlanes( pPath, eTeam, pNodeFrom, vStartPos, vAwayFromPos, fDistAway, vNormal, fDist, iPlaneCount, bAllowNegotiationLinks );
}

const qboolean __fastcall Path_FindPathFromAwayNotCrossPlanes( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vAwayFromPos, float fDistAway, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	CustomSearchInfo_FindPathAwayNotCrossPlanes info;

	info.m_vAwayFromPos[0] = vAwayFromPos[0];
	info.m_vAwayFromPos[1] = vAwayFromPos[1];
	info.m_fDistAway = fDistAway;
	info.m_fDistAwaySqrd = fDistAway * fDistAway;
	info.m_iPlaneCount = iPlaneCount;
	info.m_vNormal = vNormal;
	info.m_fDist = fDist;

	if ( info.IgnoreNode( pNodeFrom ) )
		return qfalse;

	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, NULL, qfalse, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathNear
{
	float m_fWithinDistSqrd;

	bool IsGoal( pathnode_t *pCurrent, const float *vGoalPos )
	{
		if ( Vec3DistanceSq( pCurrent->constant.vOrigin, vGoalPos ) < m_fWithinDistSqrd )
			return true;
		return false;
	}

	float EvaluateHeuristic( pathnode_t *pSuccessor, const float *vGoalPos )
	{
		vec2_t vDelta;

		vDelta[0] = pSuccessor->constant.vOrigin[0] - vGoalPos[0];
		vDelta[1] = pSuccessor->constant.vOrigin[1] - vGoalPos[1];
		return ( (float)sqrt( (double)Vec2LengthSq( vDelta ) ) );
	}

	bool IgnoreNode( pathnode_t *pNode )
	{
		return false;
	}

	float GetCostFactor( pathnode_t *pSuccessor )
	{
		return 1.0f;
	}
};

const qboolean __fastcall Path_FindPathNear( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, float fWithinDistSqrd, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathsort_t nodes[64];
	int nodeCount;
	CustomSearchInfo_FindPathNear info;

	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;

	info.m_fWithinDistSqrd = fWithinDistSqrd;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qfalse, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathNearNotCrossPlanes : CustomSearchInfo_FindPathNear
{
	int m_iPlaneCount;
	vec2_t *m_vNormal;
	float *m_fDist;

	bool IgnoreNode( pathnode_t *pNode )
	{
		int i;
		for ( i = 0; i < m_iPlaneCount; i++ )
		{
			const float *normal = m_vNormal[i];

			if ( normal[0] * pNode->constant.vOrigin[0] + ( normal[1] * pNode->constant.vOrigin[1] ) > m_fDist[i] )
				return true;
		}
		return false;
	}
};

const qboolean __fastcall Path_FindPathNearNotCrossPlanes( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, float fWithinDistSqrd, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathsort_t nodes[64];
	int nodeCount;
	CustomSearchInfo_FindPathNearNotCrossPlanes info;

	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;

	info.m_fWithinDistSqrd = fWithinDistSqrd;
	info.m_iPlaneCount = iPlaneCount;
	info.m_vNormal = vNormal;
	info.m_fDist = fDist;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qfalse, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathInCylinderNear : CustomSearchInfo_FindPathNear
{
	const actor_goal_t *goal;

	bool IgnoreNode( pathnode_t *pNode )
	{
		return Actor_PointAtGoal( pNode->constant.vOrigin, goal ) ? false : true;
	}
};

const qboolean __fastcall Path_FindPathInCylinderNear( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, const actor_goal_t *goal, float fWithinDistSqrd, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathsort_t nodes[64];
	int nodeCount;
	CustomSearchInfo_FindPathInCylinderNear info;

	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;

	info.m_fWithinDistSqrd = fWithinDistSqrd;
	info.goal = goal;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qfalse, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathInCylinderNearNotCrossPlanes : CustomSearchInfo_FindPathNear
{
	const actor_goal_t *goal;
	int m_iPlaneCount;
	vec2_t *m_vNormal;
	float *m_fDist;

	bool IgnoreNode( pathnode_t *pNode )
	{
		int i;

		if ( !Actor_PointAtGoal( pNode->constant.vOrigin, goal ) )
			return true;

		for ( i = 0; i < m_iPlaneCount; i++ )
		{
			if ( Dot2Product( m_vNormal[i], pNode->constant.vOrigin ) > m_fDist[i] )
				return true;
		}
		return false;
	}
};

const qboolean __fastcall Path_FindPathInCylinderNearNotCrossPlanes( path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, const actor_goal_t *goal, float fWithinDistSqrd, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeFrom;
	pathsort_t nodes[64];
	int nodeCount;
	CustomSearchInfo_FindPathInCylinderNearNotCrossPlanes info;

	pNodeFrom = Path_NearestNodeNotCrossPlanes( vStartPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeFrom )
		return qfalse;

	info.m_fWithinDistSqrd = fWithinDistSqrd;
	info.goal = goal;
	info.m_iPlaneCount = iPlaneCount;
	info.m_vNormal = vNormal;
	info.m_fDist = fDist;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qfalse, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathFromInCylinder : CustomSearchInfo_FindPath
{
	vec2_t m_vOrigin;
	float m_fRadiusSqrd;
	float m_fHalfHeightSqrd;

	bool IgnoreNode( pathnode_t *pNode )
	{
		vec3_t vDelta;

		vDelta[2] = pNode->constant.vOrigin[2] - m_vOrigin[2];
		if ( Square( vDelta[2] ) > m_fHalfHeightSqrd )
			return true;
		Vector2Subtract( pNode->constant.vOrigin, m_vOrigin, vDelta );
		if ( Vec2LengthSq( vDelta ) > m_fRadiusSqrd )
			return true;
		return false;
	}
};

const qboolean __fastcall Path_FindPathFromInCylinder( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vGoalPos, const float *vOrigin, float fRadiusSqrd, float fHalfHeightSqrd, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;
	CustomSearchInfo_FindPathFromInCylinder info;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;

	info.m_pNodeTo = pNodeTo;
	info.m_vOrigin[0] = vOrigin[0];
	info.m_vOrigin[1] = vOrigin[1];
	info.m_fRadiusSqrd = fRadiusSqrd;
	info.m_fHalfHeightSqrd = fHalfHeightSqrd;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qtrue, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindPathFromInCylinderNotCrossPlanes : CustomSearchInfo_FindPath
{
	vec2_t m_vOrigin;
	float m_fRadiusSqrd;
	float m_fHalfHeightSqrd;
	int m_iPlaneCount;
	vec2_t *m_vNormal;
	float *m_fDist;

	bool IgnoreNode( pathnode_t *pNode )
	{
		int i;

		vec2_t vDelta;

		if ( Square( pNode->constant.vOrigin[2] - m_vOrigin[2] ) > m_fHalfHeightSqrd )
			return true;
		Vector2Subtract( pNode->constant.vOrigin, m_vOrigin, vDelta );
		if ( Vec2LengthSq( vDelta ) > m_fRadiusSqrd )
			return true;

		for ( i = 0; i < m_iPlaneCount; i++ )
		{
			if ( pNode->constant.vOrigin[0] * m_vNormal[i][0] + m_vNormal[i][1] * pNode->constant.vOrigin[1] > m_fDist[i] )
				return true;
		}
		return false;
	}
};

const qboolean __fastcall Path_FindPathFromInCylinderNotCrossPlanes( path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vGoalPos, const float *vOrigin, float fRadiusSqrd, float fHalfHeightSqrd, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNodeTo;
	pathsort_t nodes[64];
	int nodeCount;
	CustomSearchInfo_FindPathFromInCylinderNotCrossPlanes info;

	pNodeTo = Path_NearestNodeNotCrossPlanes( vGoalPos, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK );
	if ( !pNodeTo )
		return qfalse;

	info.m_pNodeTo = pNodeTo;
	info.m_vOrigin[0] = vOrigin[0];
	info.m_vOrigin[1] = vOrigin[1];
	info.m_fRadiusSqrd = fRadiusSqrd;
	info.m_fHalfHeightSqrd = fHalfHeightSqrd;
	info.m_iPlaneCount = iPlaneCount;
	info.m_vNormal = vNormal;
	info.m_fDist = fDist;
	if ( info.IgnoreNode( pNodeFrom ) )
		return qfalse;
	return Path_AStarAlgorithm( pPath, eTeam, vStartPos, pNodeFrom, vGoalPos, qtrue, bAllowNegotiationLinks, info );
}

struct CustomSearchInfo_FindFacingNode
{
	pathnode_t *m_pNodeTo;
	pathnode_t *m_pNodeFound;

	bool IsGoal( pathnode_t *pCurrent, const float *vGoalPos )
	{
		if ( Path_NodesVisible( pCurrent, m_pNodeTo ) )
		{
			m_pNodeFound = pCurrent;
			return true;
		}
		return false;
	}

	float EvaluateHeuristic( pathnode_t *pSuccessor, const float *vGoalPos )
	{
		return 0.0f;
	}

	bool IgnoreNode( pathnode_t *pNode )
	{
		return false;
	}

	float GetCostFactor( pathnode_t *pSuccessor )
	{
		return 1.0f;
	}
};

const pathnode_t *__fastcall Path_FindFacingNode( sentient_t *pSelf, sentient_t *pOther, sentient_info_t *pInfo )
{
	pathnode_t *pNodeFrom;
	pathnode_t *pNodeTo;
	vec3_t vStartPos;
	vec3_t vGoalPos;
	CustomSearchInfo_FindFacingNode info;

	info.m_pNodeTo = Sentient_NearestNode( pSelf );
	if ( !info.m_pNodeTo )
		return NULL;

	pNodeFrom = pInfo && pInfo->pLastKnownNode ? pInfo->pLastKnownNode : Sentient_NearestNode( pOther );
	if ( !pNodeFrom )
		return NULL;
	else if ( Path_NodesVisible( pNodeFrom, info.m_pNodeTo ) )
		return pNodeFrom;

	Sentient_GetOrigin( pSelf, vGoalPos );
	if ( pInfo )
		VectorCopy( pInfo->vLastKnownPos, vStartPos );
	else
		Sentient_GetOrigin( pOther, vStartPos );

	if ( Path_AStarAlgorithm( NULL, pOther->eTeam, vStartPos, pNodeFrom, vGoalPos, qfalse, qtrue, info ) )
		return info.m_pNodeFound;
	return NULL;
}

static void __fastcall Path_TrimLastNodes( path_t *pPath, const int iNodeCount )
{
	if ( !iNodeCount )
		return;

	pPath->wPathLen -= (short)iNodeCount;
	pPath->wOrigPathLen -= (short)iNodeCount;

	if ( pPath->wDodgeCount >= 0 )
	{
		pPath->wDodgeCount -= (short)iNodeCount;
		if ( pPath->wDodgeCount < 0 )
			pPath->wDodgeCount = 0;
	}

	pPath->lookaheadNextNode -= (short)iNodeCount;
	if ( pPath->lookaheadNextNode < 0 )
	{
		pPath->lookaheadNextNode = 0;
		pPath->fLookaheadDistToNextNode = 0.0f;
	}

	pPath->wNegotiationStartNode -= (short)iNodeCount;
	if ( pPath->wNegotiationStartNode < 0 )
		pPath->wNegotiationStartNode = 0;

	if ( pPath->wPathLen > 1 )
	{
		memmove( pPath->pts, pPath->pts + iNodeCount, pPath->wOrigPathLen * sizeof( pathpoint_t ) );
	}
	else
	{
		VectorCopy( pPath->vCurrPoint, pPath->pts[0].vOrigPoint );
		pPath->wOrigPathLen = 1;
		pPath->fCurrLength = 0.0f;
		pPath->pts[0].iNodeNum = -1;
		pPath->pts[0].fOrigLength = 0.0f;
		pPath->pts[0].fDir2D[0] = 0.0f;
		pPath->pts[0].fDir2D[1] = 0.0f;
	}

	VectorCopy( pPath->pts[0].vOrigPoint, pPath->vFinalGoal );
	pPath->flags &= ~PATH_FLAG_NEEDS_REEVAL;
	pPath->iPathEndTime = 0;
}

qboolean __fastcall Path_ClipToGoal( path_t *pPath, const actor_goal_t *goal )
{
	int i;

	if ( !pPath->wPathLen )
		return qtrue;

	if ( !Actor_PointAtGoal( pPath->vCurrPoint, goal ) )
		return qfalse;

	for ( i = pPath->wPathLen - 2; i >= 0; i-- )
	{
		if ( !Actor_PointAtGoal( pPath->pts[i].vOrigPoint, goal ) )
		{
			Path_TrimLastNodes( pPath, i + 1 );
			return qtrue;
		}
	}

	return qtrue;
}

void __fastcall Path_BeginTrim( path_t *pPath, path_trim_t *pTrim )
{
	if ( pPath->wPathLen )
	{
		pTrim->iDelta = -2;
		pTrim->iIndex = pPath->wPathLen + 1;
	}
}

qboolean __fastcall Path_TrimToSeePoint( path_t *pPath, path_trim_t *pTrim, actor_t *pActor, float fMaxDistSqrd, int iIgnoreEntityNum, const float *vPoint )
{
	int i;
	vec3_t vEyeOffset;
	vec3_t vEyePos;
	qboolean bAtStart;

	if ( pPath->wPathLen <= 0 )
		return qfalse;

	i = pTrim->iIndex + pTrim->iDelta;
	if ( i >= pPath->wPathLen )
		return qfalse;

	Actor_GetEyeOffset( pActor, vEyeOffset );
	bAtStart = ( i == pPath->wPathLen - 1 );
	if ( !bAtStart )
		VectorAdd( pPath->pts[i].vOrigPoint, vEyeOffset, vEyePos );
	else
		VectorAdd( pPath->vCurrPoint, vEyeOffset, vEyePos );

	if ( Actor_CanSeePointFrom( pActor, vEyePos, vPoint, fMaxDistSqrd, iIgnoreEntityNum ) )
	{
		if ( pTrim->iDelta == -2 && !bAtStart )
		{
			pTrim->iIndex = i;
			pTrim->iDelta = 1;
			return qtrue;
		}
		Path_TrimLastNodes( pPath, i );
		return qfalse;
	}

	if ( pTrim->iDelta == 1 )
	{
		Path_TrimLastNodes( pPath, pTrim->iIndex );
		return qfalse;
	}

	if ( i == 0 )
	{
		Actor_ClearPath( pActor );
		return qfalse;
	}

	pTrim->iIndex = i;
	if ( i == 1 )
		pTrim->iDelta = -1;
	return qtrue;
}

void __fastcall Path_Begin( path_t *pPath )
{
	memset( pPath, 0, sizeof( path_t ) );
	pPath->fLookaheadAmount = 32768.0f;
	pPath->wDodgeEntity = ENTITYNUM_NONE;
}

void __fastcall Path_Clear( path_t *pPath )
{
	pPath->wPathLen = 0;
	pPath->wOrigPathLen = 0;
}

const bool __fastcall Path_Exists( const path_t *pPath )
{
	return pPath->wPathLen > 0;
}

const qboolean __fastcall Path_CompleteLookahead( const path_t *pPath )
{
	return pPath->flags & PATH_FLAG_COMPLETE_LOOKAHEAD;
}

const qboolean __fastcall Path_AttemptedCompleteLookahead( const path_t *pPath )
{
	return ( (unsigned int)pPath->flags >> 6 ) & 1;
}

const qboolean __fastcall Path_UsesObstacleNegotiation( const path_t *pPath )
{
	return pPath->wNegotiationStartNode > 0;
}

bool __fastcall Path_HasNegotiationNode( const path_t *path )
{
	if ( path->wPathLen <= 0 )
		return false;
	return path->wNegotiationStartNode > 0;
}

const qboolean __fastcall Path_AllowsObstacleNegotiation( const path_t *pPath )
{
	return ( pPath->flags & 0x10 ) != 0;
}

void __fastcall Path_GetObstacleNegotiationScript( const path_t *pPath, scr_animscript_t *animscript )
{
	pathnode_t *pNodeBegin;

	pNodeBegin = Path_ConvertIndexToNode( pPath->pts[pPath->wNegotiationStartNode].iNodeNum );
	animscript->func = pNodeBegin->constant.animscriptfunc;
	Scr_SetString( &animscript->name, pNodeBegin->constant.animscript );
}

bool __fastcall Path_NeedsReevaluation( const path_t *pPath )
{
	return ( pPath->flags & PATH_FLAG_NEEDS_REEVAL ) && pPath->wPathLen * 4 <= pPath->wOrigPathLen;
}

qboolean __fastcall Path_EncroachesPoint2D( path_t *pPath, const float *vStart, const float *vPoint, float fMinDistSqrd )
{
	int i;
	vec2_t vDelta;
	float f;
	float fLength;

	VectorMA2( vStart, pPath->fLookaheadDist, pPath->lookaheadDir, vDelta );
	Vector2Subtract( vPoint, vDelta, vDelta );
	f = vDelta[1] * pPath->lookaheadDir[0] - vDelta[0] * pPath->lookaheadDir[1];
	if ( f * f < fMinDistSqrd )
	{
		f = Dot2Product( vDelta, pPath->lookaheadDir );
		if ( f < 0.0f )
		{
			if ( Vec2LengthSq( vDelta ) < fMinDistSqrd )
				return qtrue;
		}
		else
		{
			if ( f <= pPath->fLookaheadDist )
				return qtrue;

			if ( Vec2DistanceSq( vPoint, vStart ) < fMinDistSqrd )
				return qtrue;
		}
	}

	fLength = pPath->fLookaheadDistToNextNode;
	if ( fLength != 0.0f )
	{
		i = pPath->lookaheadNextNode;
		Vector2Subtract( vPoint, pPath->pts[i].vOrigPoint, vDelta );
		f = vDelta[1] * pPath->pts[i].fDir2D[0] - vDelta[0] * pPath->pts[i].fDir2D[1];
		if ( f * f < fMinDistSqrd )
		{
			f = Dot2Product( vDelta, pPath->pts[i].fDir2D );
			if ( f < 0.0f )
			{
				if ( Vec2LengthSq( vDelta ) < fMinDistSqrd )
					return qtrue;
			}
			else
			{
				if ( f <= fLength )
					return qtrue;

				VectorMA2( vDelta, fLength, pPath->pts[i].fDir2D, vDelta );
				if ( Vec2LengthSq( vDelta ) < fMinDistSqrd )
					return qtrue;
			}
		}
	}

	for ( i = pPath->lookaheadNextNode - 1; i >= 0; i-- )
	{
		Vector2Subtract( vPoint, pPath->pts[i].vOrigPoint, vDelta );
		f = vDelta[1] * pPath->pts[i].fDir2D[0] - vDelta[0] * pPath->pts[i].fDir2D[1];
		if ( f * f >= fMinDistSqrd )
			continue;

		f = Dot2Product( vDelta, pPath->pts[i].fDir2D );
		if ( f < 0.0f )
		{
			if ( Vec2LengthSq( vDelta ) < fMinDistSqrd )
				return qtrue;
		}
		else
		{
			fLength = pPath->pts[i].fOrigLength;
			if ( f <= fLength )
				return qtrue;

			VectorMA2( vDelta, fLength, pPath->pts[i].fDir2D, vDelta );
			if ( Vec2LengthSq( vDelta ) < fMinDistSqrd )
				return qtrue;
		}
	}

	return qfalse;
}

qboolean __fastcall Path_DistanceGreaterThan( path_t *pPath, float fDist )
{
	int i;
	float totalLength;

	totalLength = pPath->fLookaheadDist + pPath->fLookaheadDistToNextNode;
	if ( pPath->wNegotiationStartNode )
		totalLength += 128.0f;
	if ( totalLength > fDist )
		return qtrue;

	if ( pPath->lookaheadNextNode )
	{
		i = pPath->lookaheadNextNode - 1;
		if ( i == pPath->wPathLen - 2 )
		{
			totalLength += pPath->fCurrLength;
			if ( totalLength > fDist )
				return qtrue;
			i--;
		}
		for ( ; i >= 0; i-- )
		{
			totalLength += pPath->pts[i].fOrigLength;
			if ( totalLength > fDist )
				return qtrue;
		}
	}

	return qfalse;
}

static void __fastcall Path_ReduceLookaheadAmount( path_t *pPath, float maxLookaheadAmountIfReduce )
{
	if ( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED )
		pPath->fLookaheadAmount = maxLookaheadAmountIfReduce * 0.75f;
	else
		pPath->fLookaheadAmount = maxLookaheadAmountIfReduce * 0.5625f;

	if ( pPath->fLookaheadAmount < 0.001f )
		pPath->fLookaheadAmount = 0.001f;

	pPath->flags &= ~( PATH_FLAG_FORWARD_LOOKAHEAD | PATH_FLAG_LOOKAHEAD_INCREASED | PATH_FLAG_COMPLETE_LOOKAHEAD );
}

qboolean __fastcall Path_FailedLookahead( path_t *pPath )
{
	return pPath->fLookaheadAmount <= 0.001f;
}

static void __fastcall Path_IncreaseLookaheadAmount( path_t *pPath )
{
	pPath->fLookaheadAmount = pPath->fLookaheadAmount * 1.1764705f + 6.4f;
	if ( pPath->fLookaheadAmount > 65536.0f )
		pPath->fLookaheadAmount = 65536.0f;

	if ( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED )
		pPath->flags |= PATH_FLAG_FORWARD_LOOKAHEAD;
	else
		pPath->flags |= PATH_FLAG_LOOKAHEAD_INCREASED;
}

bool __fastcall Path_PredictionTraceCheckForEntities( const float *vStartPos, const float *vEndPos, const int *entities, int entityCount, int entityIgnore, int mask, float *vTraceEndPos )
{
	vec3_t traceMin;
	vec3_t vDest;
	int i;

	traceMin[0] = PREDICTION_TRACE_MIN[0];
	traceMin[1] = PREDICTION_TRACE_MIN[1];
	traceMin[2] = PREDICTION_TRACE_MIN[2];

	vDest[0] = vEndPos[0];
	vDest[1] = vEndPos[1];
	vDest[2] = vStartPos[2];

	for ( i = 0; i < entityCount; i++ )
	{
		gentity_t *ent = SV_GentityNum( entities[i] );
		float stepheight = ( ent && ent->actor && ent->actor->Physics.prone ) ? 10.0f : 18.0f;
		traceMin[2] = PREDICTION_TRACE_MIN[2] + stepheight;

		if ( SV_SightTraceToEntity( vStartPos, traceMin, PREDICTION_TRACE_MAX, vDest, entities[i], -1 ) )
		{
			VectorCopy( vStartPos, vTraceEndPos );
			return false;
		}
	}

	return Path_PredictionTrace( vStartPos, vEndPos, entityIgnore, mask, vTraceEndPos, 18.0f );
}

bool __fastcall Path_PredictionTrace( const float *vStartPos, const float *vEndPos, int entityIgnore, int mask, float *vTraceEndPos, float stepheight )
{
	trace_t trace;
	vec3_t vSource;
	vec3_t vDown;
	vec3_t vDest;
	vec3_t traceMin;
	actor_t *actor;

	traceMin[0] = PREDICTION_TRACE_MIN[0];
	traceMin[1] = PREDICTION_TRACE_MIN[1];
	traceMin[2] = PREDICTION_TRACE_MIN[2] + stepheight;

	vDest[0] = vEndPos[0];
	vDest[1] = vEndPos[1];
	vDest[2] = vStartPos[2];
	VectorCopy( vStartPos, vSource );

	for ( ;; )
	{
		G_TraceCapsule( &trace, vSource, traceMin, PREDICTION_TRACE_MAX, vDest, entityIgnore, mask );
		Vec3Lerp( vSource, vDest, trace.fraction, vTraceEndPos );

		if ( !trace.allsolid && trace.fraction == 1.0f )
		{
			vSource[0] = vTraceEndPos[0];
			vSource[1] = vTraceEndPos[1];
			vDown[0] = vTraceEndPos[0];
			vDown[1] = vTraceEndPos[1];
			vDown[2] = vSource[2] - 72.0f;

			G_TraceCapsule( &trace, vSource, traceMin, PREDICTION_TRACE_MAX, vDown, entityIgnore, mask );
			Vec3Lerp( vSource, vDown, trace.fraction, vTraceEndPos );

			if ( vTraceEndPos[2] >= vSource[2] && trace.fraction != 1.0f && trace.normal[2] < 0.7f )
				return false;

			vTraceEndPos[2] += stepheight;
			return fabsf( vTraceEndPos[2] - vEndPos[2] ) < 72.0f;
		}

		if ( level.gentities[trace.entityNum].sentient )
		{
			actor = level.gentities[trace.entityNum].actor;
			if ( !actor )
				return false;

			if ( ( actor->eAnimMode != AI_ANIM_MOVE_CODE || !actor->moveMode )
				&& ( !actor->pPileUpActor || actor->pPileUpActor->ent->s.number != entityIgnore ) )
			{
				return false;
			}
			mask &= ~CONTENTS_ACTOR;
		}
		else if ( Vec2DistanceSq( vTraceEndPos, vSource ) < 225.0f )
		{
			return false;
		}

		vSource[0] = vTraceEndPos[0];
		vSource[1] = vTraceEndPos[1];
		vDown[0] = vTraceEndPos[0];
		vDown[1] = vTraceEndPos[1];
		vDown[2] = vSource[2] - 72.0f;

		G_TraceCapsule( &trace, vSource, traceMin, PREDICTION_TRACE_MAX, vDown, entityIgnore, mask );
		Vec3Lerp( vSource, vDown, trace.fraction, vTraceEndPos );

		if ( vTraceEndPos[2] >= vSource[2] && trace.fraction != 1.0f && trace.normal[2] < 0.7f )
			return false;

		vSource[2] = vTraceEndPos[2] + stepheight;
		vDest[2] = vSource[2];
	}
}

qboolean Path_LookaheadPredictionTrace( path_t *pPath, const float *vStartPos, const float *vEndPos )
{
	int entities[1];
	int mask;
	vec3_t vTraceEndPos;

	mask = PATH_MASK_DEFAULT;
	if ( pPath->wDodgeCount != 0 && pPath->wDodgeEntity != ENTITYNUM_NONE )
	{
		if ( level.gentities[pPath->wDodgeEntity].actor )
		{
			entities[0] = pPath->wDodgeEntity;
			return Path_PredictionTraceCheckForEntities( vStartPos, vEndPos, entities, 1, ENTITYNUM_NONE, PATH_MASK_DEFAULT, vTraceEndPos );
		}
		mask = PATH_MASK_BODY;
	}

	return Path_PredictionTrace( vStartPos, vEndPos, ENTITYNUM_NONE, mask, vTraceEndPos, 18.0f );
}

static void __fastcall Path_UpdateLookaheadAmount( path_t *pPath, const float *vStartPos, const float *vLookaheadPos, qboolean bReduceLookaheadAmount, float dist, int lookaheadNextNode, float maxLookaheadAmountIfReduce )
{
	float fLength;

	if ( pPath->lookaheadNextNode >= pPath->wPathLen - 1 )
	{
		pPath->fLookaheadDistToNextNode = 0.0f;
		pPath->lookaheadNextNode = pPath->wPathLen - 1;
	}

	if ( bReduceLookaheadAmount )
	{
		Path_ReduceLookaheadAmount( pPath, maxLookaheadAmountIfReduce );
	}
	else if ( !Path_LookaheadPredictionTrace( pPath, vStartPos, vLookaheadPos ) )
	{
		float segLen;
		if ( pPath->lookaheadNextNode != pPath->wPathLen - 2 )
			segLen = pPath->pts[pPath->lookaheadNextNode].fOrigLength;
		else
			segLen = pPath->fCurrLength;

		if ( ( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED ) && pPath->lookaheadNextNode < pPath->wPathLen && pPath->fLookaheadDistToNextNode <= segLen )
		{
			Path_ReduceLookaheadAmount( pPath, maxLookaheadAmountIfReduce );
			return;
		}
		Path_ReduceLookaheadAmount( pPath, maxLookaheadAmountIfReduce );
	}
	else
	{
		Path_IncreaseLookaheadAmount( pPath );
	}

	VectorSubtract( vLookaheadPos, vStartPos, pPath->lookaheadDir );
	fLength = Vec2Normalize( pPath->lookaheadDir );
	pPath->fLookaheadDist = fLength;
	pPath->lookaheadDir[2] = ( fLength != 0.0f ) ? ( pPath->lookaheadDir[2] / fLength ) : 0.0f;
	pPath->fLookaheadDistToNextNode = dist;
	pPath->lookaheadNextNode = (short)lookaheadNextNode;
}

qboolean __fastcall Path_IsTrimmed( path_t *pPath )
{
	pathpoint_t *pt;

	if ( pPath->wPathLen - 1 <= pPath->wNegotiationStartNode )
		return qfalse;

	pt = &pPath->pts[pPath->wPathLen - 1];
	if ( pt->iNodeNum < 0 )
		return qfalse;
	if ( pPath->pts[pPath->wPathLen - 2].iNodeNum < 0 )
		return qfalse;
	if ( pPath->flags & PATH_FLAG_TRIMMED )
		return qfalse;
	if ( Path_FailedLookahead( pPath ) )
		return qfalse;
	if ( pPath->wPathLen == pPath->wOrigPathLen && VectorCompare( pPath->vCurrPoint, pt->vOrigPoint ) )
		return qfalse;
	return qtrue;
}

static void __fastcall Path_TrimCompletedPath( path_t *pPath, const float *vStartPos )
{
	int i;
	pathpoint_t *pt;
	pathpoint_t *prevPt;
	vec2_t delta;
	vec2_t prevDelta;
	volatile float d1; // keeps the subtraction exact
	volatile float d2;
	float fraction;
	float fLength;
	float dist;
	qboolean bAtStart;

	bAtStart = qtrue;
	i = pPath->wPathLen - 2;
	for ( ;; )
	{
		if ( i < pPath->wNegotiationStartNode )
			return;

		pt = &pPath->pts[i];
		Vector2Subtract( pt->vOrigPoint, vStartPos, delta );
		d2 = Dot2Product( pPath->lookaheadDir, delta );
		if ( d2 <= 0.0f )
		{
			i--;
			bAtStart = qfalse;
			continue;
		}
		break;
	}

	prevPt = &pPath->pts[i + 1];
	if ( !bAtStart )
	{
		Vector2Subtract( prevPt->vOrigPoint, vStartPos, prevDelta );
		fLength = pt->fOrigLength;
	}
	else
	{
		Vector2Subtract( pPath->vCurrPoint, vStartPos, prevDelta );
		fLength = pPath->fCurrLength;
	}
	d1 = Dot2Product( prevDelta, pPath->lookaheadDir );

	fraction = d1 / ( d1 - d2 );
	dist = fLength * fraction;
	if ( dist >= fLength )
	{
		if ( i <= pPath->wNegotiationStartNode )
			return;
		VectorCopy( pt->vOrigPoint, pPath->vCurrPoint );
		i--;
		pPath->fCurrLength = pPath->pts[i].fOrigLength;
	}
	else if ( !bAtStart )
	{
		pPath->vCurrPoint[0] = prevPt->vOrigPoint[0] + pt->fDir2D[0] * dist;
		pPath->vCurrPoint[1] = prevPt->vOrigPoint[1] + pt->fDir2D[1] * dist;
		pPath->vCurrPoint[2] = prevPt->vOrigPoint[2] + ( pt->vOrigPoint[2] - prevPt->vOrigPoint[2] ) * fraction;
		pPath->fCurrLength = pt->fOrigLength - dist;
	}
	else
	{
		pPath->vCurrPoint[0] += pt->fDir2D[0] * dist;
		pPath->vCurrPoint[1] += pt->fDir2D[1] * dist;
		pPath->vCurrPoint[2] += ( pt->vOrigPoint[2] - pPath->vCurrPoint[2] ) * fraction;
		pPath->fCurrLength -= dist;
	}

	if ( pPath->wDodgeCount < 0 )
	{
		pPath->wPathLen = i + 2;
	}
	else
	{
		pPath->wDodgeCount -= pPath->wPathLen;
		pPath->wPathLen = i + 2;
		pPath->wDodgeCount += pPath->wPathLen;
		if ( pPath->wDodgeCount < 0 )
			pPath->wDodgeCount = 0;
	}
}

static void __fastcall Path_ExpandLookahead( path_t *pPath, const float *vStartPos )
{
	pathpoint_t *pt;
	pathpoint_t *nextPt;
	int i;
	float d1;
	float d2;
	vec2_t delta;
	float fraction;
	float height;
	float amount;
	float amountInc;
	float largestAmount;

	largestAmount = pPath->fLookaheadAmount * ( ( 1.0f - 0.85f ) / 0.85f );
	i = pPath->wPathLen - 1;
	nextPt = &pPath->pts[i - 1];
	Vector2Subtract( nextPt->vOrigPoint, vStartPos, delta );
	height = I_fabs( delta[1] * nextPt->fDir2D[0] - delta[0] * nextPt->fDir2D[1] );
	amount = -( height * pPath->fCurrLength );

	for ( ;; )
	{
		pt = &pPath->pts[i];
		Vector2Subtract( pt->vOrigPoint, vStartPos, delta );
		if ( Vec2LengthSq( delta ) > 65536.0f )
		{
			pPath->flags |= PATH_FLAG_TRIMMED;
			goto snapToPoint;
		}

		d1 = Dot2Product( delta, pPath->lookaheadDir );
		if ( d1 > 0.0f )
		{
			amountInc = height * nextPt->fOrigLength;
			amount += amountInc;
			if ( amount >= largestAmount )
			{
				fraction = ( amount - largestAmount ) / amountInc;
				amount -= amountInc;
				goto handleFraction;
			}

			i++;
			if ( i >= pPath->wOrigPathLen )
			{
				pPath->fCurrLength = nextPt->fOrigLength;
				VectorCopy( pt->vOrigPoint, pPath->vCurrPoint );
				pPath->wPathLen = pPath->wOrigPathLen;
				goto updateAmount;
			}
			nextPt = pt;
			height = I_fabs( delta[1] * nextPt->fDir2D[0] - delta[0] * nextPt->fDir2D[1] );
			continue;
		}

		Vector2Subtract( nextPt->vOrigPoint, vStartPos, delta );
		d2 = Dot2Product( delta, pPath->lookaheadDir );
		if ( d2 > 0.0f )
		{
			float dist;

			fraction = d1 / ( d1 - d2 );

handleFraction:
			dist = nextPt->fOrigLength * fraction;
			if ( dist >= nextPt->fOrigLength )
			{
				i--;
				if ( i <= pPath->wNegotiationStartNode )
					return;
				VectorCopy( nextPt->vOrigPoint, pPath->vCurrPoint );
				pPath->fCurrLength = pPath->pts[i - 1].fOrigLength;
				goto setPathLen;
			}

			pPath->fCurrLength = nextPt->fOrigLength - dist;
			amount += height * pPath->fCurrLength;
			pPath->vCurrPoint[0] = pt->vOrigPoint[0] + nextPt->fDir2D[0] * dist;
			pPath->vCurrPoint[1] = pt->vOrigPoint[1] + nextPt->fDir2D[1] * dist;
			pPath->vCurrPoint[2] = pt->vOrigPoint[2] + ( nextPt->vOrigPoint[2] - pt->vOrigPoint[2] ) * fraction;

setPathLen:
			pPath->wPathLen = i + 1;
		}
		else
		{
snapToPoint:
			VectorCopy( nextPt->vOrigPoint, pPath->vCurrPoint );
			pPath->fCurrLength = ( i > pPath->wNegotiationStartNode + 1 ) ? pPath->pts[i - 2].fOrigLength : 0.0f;
			amount += height * nextPt->fOrigLength;
			pPath->wPathLen = i;
		}
		break;
	}

updateAmount:
	if ( amount <= 0.0f )
		return;
	if ( !( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED ) )
		amount *= 0.75f;
	pPath->fLookaheadAmount += amount;
	if ( pPath->fLookaheadAmount > 65536.0f )
		pPath->fLookaheadAmount = 65536.0f;
}

static void __fastcall Path_CalcLookahead( path_t *pPath, const float *vStartPos, qboolean bReduceLookaheadAmount )
{
	int i;
	float height;
	float totalArea;
	float lookaheadAmount;
	float dist;
	vec3_t vLookaheadPos;
	qboolean bAtStart;

	totalArea = 0.0f;
	lookaheadAmount = pPath->fLookaheadAmount;
	bAtStart = qtrue;

	i = pPath->wPathLen - 2;
	while ( i >= pPath->wNegotiationStartNode )
	{
		pathpoint_t *pt = &pPath->pts[i];
		float fLength;
		vec2_t vDelta;

		Vector2Subtract( pt->vOrigPoint, vStartPos, vDelta );
		height = I_fabs( vDelta[1] * pt->fDir2D[0] - vDelta[0] * pt->fDir2D[1] );
		fLength = !bAtStart ? pt->fOrigLength : pPath->fCurrLength;
		totalArea += height * fLength;

		if ( totalArea < lookaheadAmount )
		{
			i--;
			bAtStart = qfalse;
			continue;
		}

		dist = ( totalArea - lookaheadAmount ) / height;
		if ( dist > fLength )
			dist = fLength;

		vLookaheadPos[0] = pt->vOrigPoint[0] - pt->fDir2D[0] * dist;
		vLookaheadPos[1] = pt->vOrigPoint[1] - pt->fDir2D[1] * dist;
		if ( !bAtStart )
			vLookaheadPos[2] = pt->vOrigPoint[2] - ( ( pt->vOrigPoint[2] - pt[1].vOrigPoint[2] ) / fLength ) * dist;
		else
			vLookaheadPos[2] = pt->vOrigPoint[2] - ( ( pt->vOrigPoint[2] - pPath->vCurrPoint[2] ) / fLength ) * dist;

		pPath->flags &= ~( PATH_FLAG_ATTEMPTED_COMPLETE | PATH_FLAG_COMPLETE_LOOKAHEAD );
		Path_UpdateLookaheadAmount( pPath, vStartPos, vLookaheadPos, bReduceLookaheadAmount, dist, i, lookaheadAmount );
		return;
	}

	pPath->flags |= PATH_FLAG_ATTEMPTED_COMPLETE | PATH_FLAG_COMPLETE_LOOKAHEAD;
	if ( pPath->wPathLen - 1 != pPath->wNegotiationStartNode )
		Path_UpdateLookaheadAmount( pPath, vStartPos, pPath->pts[pPath->wNegotiationStartNode].vOrigPoint, bReduceLookaheadAmount, 0.0f, pPath->wNegotiationStartNode, totalArea );
	else
		Path_UpdateLookaheadAmount( pPath, vStartPos, pPath->vCurrPoint, bReduceLookaheadAmount, 0.0f, pPath->wNegotiationStartNode, totalArea );

	if ( totalArea > 32768.0f )
	{
		if ( pPath->fLookaheadAmount > totalArea )
			pPath->fLookaheadAmount = totalArea;
	}
	else if ( pPath->fLookaheadAmount > 32768.0f )
	{
		pPath->fLookaheadAmount = 32768.0f;
	}
}

qboolean __fastcall Path_GetForwardStartPos( path_t *pPath, const float *vStartPos, float *vForwardStartPos )
{
	if ( pPath->wPathLen <= 1 )
		return qfalse;
	if ( pPath->flags & PATH_FLAG_COMPLETE_LOOKAHEAD )
		return qfalse;

	if ( pPath->fLookaheadDist > 60.0f )
	{
		VectorMA2( vStartPos, 60.0f, pPath->lookaheadDir, vForwardStartPos );
		return qtrue;
	}

	VectorMA2( vStartPos, pPath->fLookaheadDist, pPath->lookaheadDir, vForwardStartPos );
	return qtrue;
}

static void __fastcall Path_UpdateForwardLookahead( path_t *pPath, const float *vStartPos )
{
	vec2_t vForwardStartPos;
	int i;
	vec2_t delta;
	vec2_t prevDelta;
	pathpoint_t *pt;
	pathpoint_t *prevPt;
	volatile float d1; // keeps the subtraction exact
	volatile float d2;
	float fLength;
	qboolean bAtStart;
	float height;
	float fraction;
	float totalArea;
	float lookaheadAmount;
	vec2_t vDelta;
	float dist;

	if ( !( pPath->flags & PATH_FLAG_FORWARD_LOOKAHEAD ) || !Path_GetForwardStartPos( pPath, vStartPos, vForwardStartPos ) )
	{
		Vector2Copy( pPath->lookaheadDir, pPath->forwardLookaheadDir2D );
		return;
	}

	Vector2Subtract( pPath->vCurrPoint, vForwardStartPos, delta );
	if ( Dot2Product( delta, pPath->lookaheadDir ) > 0.0f )
	{
		Vector2Copy( pPath->lookaheadDir, pPath->forwardLookaheadDir2D );
		return;
	}

	bAtStart = qtrue;
	i = pPath->wPathLen - 2;
	for ( ;; )
	{
		if ( i < pPath->wNegotiationStartNode )
		{
			Vector2Copy( pPath->lookaheadDir, pPath->forwardLookaheadDir2D );
			return;
		}

		pt = &pPath->pts[i];
		Vector2Subtract( pt->vOrigPoint, vForwardStartPos, delta );
		d2 = Dot2Product( delta, pPath->lookaheadDir );
		if ( d2 <= 0.0f )
		{
			i--;
			bAtStart = qfalse;
			continue;
		}
		break;
	}

	prevPt = &pPath->pts[i + 1];
	if ( !bAtStart )
	{
		Vector2Subtract( prevPt->vOrigPoint, vForwardStartPos, prevDelta );
		fLength = pt->fOrigLength;
	}
	else
	{
		Vector2Subtract( pPath->vCurrPoint, vForwardStartPos, prevDelta );
		fLength = pPath->fCurrLength;
	}
	d1 = Dot2Product( prevDelta, pPath->lookaheadDir );

	fraction = d1 / ( d1 - d2 );
	lookaheadAmount = pPath->fLookaheadAmount;
	Vector2Subtract( pt->vOrigPoint, vForwardStartPos, vDelta );
	height = I_fabs( vDelta[1] * pt->fDir2D[0] - vDelta[0] * pt->fDir2D[1] );
	totalArea = ( fLength - fraction * fLength ) * height;
	if ( totalArea >= lookaheadAmount )
	{
		dist = ( totalArea - lookaheadAmount ) / height;
		pPath->forwardLookaheadDir2D[0] = pt->vOrigPoint[0] - pt->fDir2D[0] * dist - vForwardStartPos[0];
		pPath->forwardLookaheadDir2D[1] = pt->vOrigPoint[1] - pt->fDir2D[1] * dist - vForwardStartPos[1];
		Vec2Normalize( pPath->forwardLookaheadDir2D );
		return;
	}

	while ( i > pPath->wNegotiationStartNode )
	{
		i--;
		pt = &pPath->pts[i];
		Vector2Subtract( pt->vOrigPoint, vForwardStartPos, vDelta );
		height = I_fabs( vDelta[1] * pt->fDir2D[0] - vDelta[0] * pt->fDir2D[1] );
		totalArea += height * pt->fOrigLength;
		if ( totalArea < lookaheadAmount )
			continue;

		dist = ( totalArea - lookaheadAmount ) / height;
		pPath->forwardLookaheadDir2D[0] = pt->vOrigPoint[0] - pt->fDir2D[0] * dist - vForwardStartPos[0];
		pPath->forwardLookaheadDir2D[1] = pt->vOrigPoint[1] - pt->fDir2D[1] * dist - vForwardStartPos[1];
		Vec2Normalize( pPath->forwardLookaheadDir2D );
		return;
	}

	pt = &pPath->pts[pPath->wNegotiationStartNode];
	Vector2Subtract( pt->vOrigPoint, vForwardStartPos, pPath->forwardLookaheadDir2D );
	Vec2Normalize( pPath->forwardLookaheadDir2D );
}

void __fastcall Path_UpdateLookahead( path_t *pPath, const float *vStartPos, qboolean bReduceLookaheadAmount, qboolean bTrimAmount )
{
	float dot;

	pPath->flags &= ~PATH_FLAG_TRIMMED;

	if ( pPath->wNegotiationStartNode != pPath->wPathLen - 1 )
	{
		vec2_t delta;

		Vector2Subtract( pPath->vCurrPoint, vStartPos, delta );
		dot = Dot2Product( delta, pPath->lookaheadDir );

		if ( dot <= 0.0f )
		{
			if ( Path_NeedsReevaluation( pPath ) )
			{
				Path_FindPath( pPath, pPath->eTeam, vStartPos, pPath->vFinalGoal, Path_AllowsObstacleNegotiation( pPath ) );
				return;
			}
			if ( ( pPath->flags & PATH_FLAG_LOOKAHEAD_INCREASED ) || pPath->fLookaheadAmount <= 16384.0f )
			{
				Path_TrimCompletedPath( pPath, vStartPos );
			}
			if ( bTrimAmount )
			{
				Path_SubtractTrimmedAmount( pPath, vStartPos );
			}
		}
		else if ( pPath->fLookaheadAmount >= 64.0f )
		{
			Path_ExpandLookahead( pPath, vStartPos );
		}

		Path_CalcLookahead( pPath, vStartPos, bReduceLookaheadAmount );
	}
	else
	{
		float fLength;

		VectorSubtract( pPath->vCurrPoint, vStartPos, pPath->lookaheadDir );
		fLength = Vec2Normalize( pPath->lookaheadDir );
		pPath->fLookaheadDist = fLength;
		pPath->lookaheadDir[2] = ( fLength != 0.0f ) ? ( pPath->lookaheadDir[2] / fLength ) : 0.0f;
		pPath->fLookaheadDistToNextNode = 0.0f;
		pPath->lookaheadNextNode = pPath->wNegotiationStartNode;
		pPath->flags |= PATH_FLAG_ATTEMPTED_COMPLETE | PATH_FLAG_COMPLETE_LOOKAHEAD;
	}

	Path_UpdateForwardLookahead( pPath, vStartPos );
}

void __fastcall Path_DebugDraw( path_t *pPath, const float *vStartPos, qboolean bDrawLookahead )
{
	vec3_t v1;
	vec3_t v2;
	int i;

	if ( !pPath->wPathLen )
		return;

	if ( bDrawLookahead )
	{
		VectorCopy( vStartPos, v1 );
		VectorScale( pPath->lookaheadDir, pPath->fLookaheadDist, v2 );
		VectorAdd( vStartPos, v2, v2 );
		v1[2] += 16.0f;
		v2[2] += 16.0f;
		G_DebugLine( v1, v2, colorRed, qfalse, 0 );
	}

	VectorCopy( vStartPos, v1 );
	v1[2] += 16.0f;
	i = pPath->wPathLen - 1;
	VectorCopy( pPath->vCurrPoint, v2 );
	v2[2] += 16.0f;
	if ( i != pPath->wNegotiationStartNode - 1 )
		G_DebugLine( v1, v2, colorBlue, qfalse, 0 );
	else
		G_DebugLine( v1, v2, colorCyan, qfalse, 0 );
	VectorCopy( v2, v1 );

	while ( i )
	{
		i--;
		VectorCopy( pPath->pts[i].vOrigPoint, v2 );
		v2[2] += 16.0f;
		if ( i != pPath->wNegotiationStartNode - 1 )
			G_DebugLine( v1, v2, colorBlue, qfalse, 0 );
		else
			G_DebugLine( v1, v2, colorCyan, qfalse, 0 );
		VectorCopy( v2, v1 );
	}
}

bool __fastcall Path_WithinApproxDist( path_t *pPath, float checkDist )
{
	int i;
	float fDist;

	if ( !pPath->wPathLen )
		return true;

	fDist = pPath->fLookaheadDist + pPath->fLookaheadDistToNextNode;
	if ( pPath->lookaheadNextNode == pPath->wNegotiationStartNode )
		return fDist < checkDist;

	i = pPath->lookaheadNextNode - 1;
	if ( i == pPath->wPathLen - 2 )
	{
		fDist += pPath->fCurrLength;
		i--;
	}
	if ( fDist >= checkDist )
		return false;
	for ( ; i >= pPath->wNegotiationStartNode; i-- )
	{
		fDist += pPath->pts[i].fOrigLength;
		if ( fDist >= checkDist )
			return false;
	}

	return true;
}

int __fastcall Path_AllowedStancesForPath( path_t *pPath )
{
	int i;

	i = pPath->wPathLen - 1;
	if ( !VectorCompare( pPath->vCurrPoint, pPath->pts[i].vOrigPoint ) )
		i--;

	while ( i >= pPath->wNegotiationStartNode )
	{
		if ( pPath->pts[i].iNodeNum >= 0 )
			break;
		i--;
	}

	if ( i < pPath->wNegotiationStartNode )
	{
		i = pPath->wPathLen - 1;
		if ( pPath->pts[i].iNodeNum < 0 )
			return 7;
	}

	return Path_AllowedStancesForNode( Path_ConvertIndexToNode( pPath->pts[i].iNodeNum ) );
}

bool __fastcall Path_AttemptDodge( path_t *pPath, const float *vOrg, const float *vDodgeStart, const float *vDodgeEnd, int startIndex, const int *entities, int entityCount, int entityIgnore, int mask, qboolean bCheckLookahead )
{
	pathpoint_t *pt;
	vec3_t vEnd;
	float dist;
	vec3_t vNewDodgeStart;
	vec3_t vNewDodgeEnd;
	vec3_t vTraceEndPos;
	vec2_t vDelta;
	int maxIndex;
	int excess;

	Path_PredictionTraceCheckForEntities( vOrg, vDodgeStart, entities, entityCount, entityIgnore, mask, vNewDodgeStart );
	Path_PredictionTraceCheckForEntities( vNewDodgeStart, vDodgeEnd, entities, entityCount, entityIgnore, mask, vNewDodgeEnd );

	pt = &pPath->pts[startIndex];

	if ( startIndex < pPath->wNegotiationStartNode )
		goto checkLookahead;

	if ( !Path_PredictionTraceCheckForEntities( vNewDodgeEnd, pt->vOrigPoint, entities, entityCount, entityIgnore, mask, vTraceEndPos ) )
	{
		maxIndex = pPath->wPathLen - 2;
		if ( pPath->wDodgeCount > 0 )
			maxIndex -= pPath->wDodgeCount;
		if ( startIndex >= maxIndex )
			goto checkLookahead;

		startIndex++;
		pt = &pPath->pts[startIndex];
		if ( !Path_PredictionTraceCheckForEntities( vNewDodgeEnd, pt->vOrigPoint, entities, entityCount, entityIgnore, mask, vTraceEndPos ) )
		{
checkLookahead:
			if ( !bCheckLookahead )
				return false;

			Vector2Subtract( vNewDodgeEnd, vNewDodgeStart, vDelta );
			dist = Vec2Normalize( vDelta );
			if ( dist <= 15.0f )
				VectorCopy( vNewDodgeStart, vNewDodgeEnd );
			else
				VectorMA2( vNewDodgeEnd, -15.0f, vDelta, vNewDodgeEnd );

			startIndex = pPath->lookaheadNextNode;
			pt = &pPath->pts[startIndex];
			VectorMA2( vOrg, pPath->fLookaheadDist, pPath->lookaheadDir, vEnd );
			vEnd[2] = pt->vOrigPoint[2];

			if ( !Path_PredictionTraceCheckForEntities( vNewDodgeEnd, vEnd, entities, entityCount, entityIgnore, mask, vTraceEndPos ) )
				return false;

			excess = startIndex - 28;
			if ( excess > 0 )
			{
				Path_TrimLastNodes( pPath, excess );
				pt -= excess;
				startIndex -= excess;
			}

			dist = pPath->fLookaheadDistToNextNode;
			pt[1].vOrigPoint[0] = pt->vOrigPoint[0] - pt->fDir2D[0] * dist;
			pt[1].vOrigPoint[1] = pt->vOrigPoint[1] - pt->fDir2D[1] * dist;
			pt[1].vOrigPoint[2] = pt->vOrigPoint[2] - ( pt->vOrigPoint[2] - pt[1].vOrigPoint[2] ) / pt->fOrigLength * dist;
			pt->fOrigLength = dist;
			startIndex++;
			pPath->lookaheadNextNode = (short)startIndex;
			pPath->fLookaheadDistToNextNode = 0.0f;
			pt++;
			pt->iNodeNum = -1;
			goto insertPoints;
		}
	}

	excess = startIndex - 29;
	if ( excess > 0 )
	{
		Path_TrimLastNodes( pPath, excess );
		pt -= excess;
		startIndex -= excess;
	}

insertPoints:
	pPath->wDodgeCount = 0;

	if ( pt->vOrigPoint[0] != vNewDodgeEnd[0] || pt->vOrigPoint[1] != vNewDodgeEnd[1] )
	{
		pt->fOrigLength = Path_GetPathDir( pt->fDir2D, vNewDodgeEnd, pt->vOrigPoint );
		pt++;
		startIndex++;
		pPath->wDodgeCount++;
		VectorCopy( vNewDodgeEnd, pt->vOrigPoint );
		pt->iNodeNum = -1;
	}

	if ( vNewDodgeStart[0] != vNewDodgeEnd[0] || vNewDodgeStart[1] != vNewDodgeEnd[1] )
	{
		pt->fOrigLength = Path_GetPathDir( pt->fDir2D, vNewDodgeStart, vNewDodgeEnd );
		pt++;
		startIndex++;
		pPath->wDodgeCount++;
		VectorCopy( vNewDodgeStart, pt->vOrigPoint );
		pt->iNodeNum = -1;
	}

	pPath->fCurrLength = pt[-1].fOrigLength;
	VectorCopy( vNewDodgeStart, pPath->vCurrPoint );
	pt->fOrigLength = 0.0f;
	pt->fDir2D[0] = 0.0f;
	pt->fDir2D[1] = 0.0f;
	pPath->flags &= ~( PATH_FLAG_FORWARD_LOOKAHEAD | PATH_FLAG_ATTEMPTED_COMPLETE | PATH_FLAG_LOOKAHEAD_INCREASED | PATH_FLAG_COMPLETE_LOOKAHEAD );
	pPath->wPathLen = (short)( startIndex + 1 );
	pPath->wOrigPathLen = (short)( startIndex + 1 );
	Path_TransferLookahead( pPath, vOrg );
	return true;
}

qboolean __fastcall Path_MayFaceEnemy( path_t *pPath, float *vEnemyDir, float *vOrg )
{
	int timeSincePath;
	float fLerp;

	timeSincePath = level.time - pPath->iPathTime;
	if ( timeSincePath < 300 )
		return qtrue;
	if ( !Path_DistanceGreaterThan( pPath, 128.0f ) )
		return qtrue;

	{
		const float *vDir = vEnemyDir;
		fLerp = ( Dot2Product( pPath->lookaheadDir, vDir ) + 1.0f ) * 0.5f;
	}
	if ( pPath->fLookaheadDist < 72.0f - fLerp * 48.0f )
		return qfalse;
	if ( (float)timeSincePath >= fLerp * 3500.0f + 1500.0f )
		return qfalse;
	return qtrue;
}

qboolean __fastcall Path_ContainsBadPlaceLink( path_t *pPath, team_t eTeam )
{
	int i;

	for ( i = pPath->wPathLen - 2; i >= 0; i-- )
	{
		if ( pPath->pts[i].iNodeNum >= 0 && pPath->pts[i + 1].iNodeNum >= 0 )
		{
			if ( Path_IsBadPlaceLink( pPath->pts[i + 1].iNodeNum, pPath->pts[i].iNodeNum, eTeam ) )
				return qtrue;
		}
	}

	return qfalse;
}
