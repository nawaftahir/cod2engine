#include "g_local.h"
#include "savememory.h"

glob_type glob;
// Unused; original name unknown.
int snUnref4, snUnref5;

static const float SENTIENT_ACTOR_HEAD_HEIGHT = 6.0f;

void Sentient_DissociateSentient( sentient_t *self, sentient_t *other, team_t eOtherTeam );

/*
==============
Sentient_Alloc
==============
*/
sentient_t *Sentient_Alloc()
{
	static const int unused = 2;
	int i;
	sentient_t *pSentient;

	(void)unused;

	for ( i = 0; i < (int)ARRAY_COUNT(g_sentients); i++ )
	{
		pSentient = &level.sentients[i];

		if ( pSentient->inuse )
		{
			continue;
		}

		memset(pSentient, 0, sizeof(*pSentient));
		pSentient->inuse = true;
		return pSentient;
	}

	Com_DPrintf("Sentient allocation failed\n");
	return NULL;
}

/*
==============
Sentient_Free
==============
*/
void Sentient_Free( sentient_t *sentient )
{
	G_FreeEntityRefs(sentient->ent);
	Sentient_Dissociate(sentient);
	sentient->ent->sentient = NULL;
	Scr_FreeSentientFields(sentient);
	sentient->inuse = false;
}

/*
==============
Sentient_Dissociate
==============
*/
void Sentient_Dissociate( sentient_t *pSentient )
{
	sentient_t *other;
	team_t eOldTeam;

	Sentient_SetEnemy(pSentient, NULL, qfalse);

	if ( pSentient->pClaimedNode )
	{
		Path_RelinquishNodeNow(pSentient);
	}

	Path_DissociateSentient(pSentient);
	eOldTeam = pSentient->eTeam;
	pSentient->eTeam = TEAM_DEAD;

	for ( other = Sentient_FirstSentient(-1); other; other = Sentient_NextSentient(other, -1) )
	{
		if ( other != pSentient )
		{
			Sentient_DissociateSentient(other, pSentient, eOldTeam);
		}
	}
}

/*
==============
Sentient_DissociateSentient
==============
*/
void Sentient_DissociateSentient( sentient_t *self, sentient_t *other, team_t eOtherTeam )
{
	actor_t *actor;

	actor = self->ent->actor;

	if ( actor )
	{
		Actor_DissociateSentient(actor, other, eOtherTeam);
	}

	if ( self->enemy == other )
	{
		self->enemy = NULL;

		if ( actor )
		{
			actor->lastEnemySightPosValid = false;
		}
	}
}

/*
==============
Sentient_GetOrigin
==============
*/
void Sentient_GetOrigin( const sentient_t *self, float *vOriginOut )
{
	VectorCopy(self->ent->r.currentOrigin, vOriginOut);
}

/*
==============
Sentient_GetForwardDir
==============
*/
void Sentient_GetForwardDir( sentient_t *self, float *vDirOut )
{
	YawVectors(self->ent->r.currentAngles[YAW], vDirOut, NULL);
}

/*
==============
Sentient_GetVelocity
==============
*/
void Sentient_GetVelocity( const sentient_t *self, float *vVelOut )
{
	if ( self->ent->actor )
	{
		VectorCopy(self->ent->actor->Physics.vVelocity, vVelOut);
	}
	else
	{
		VectorCopy(self->ent->client->ps.velocity, vVelOut);
	}
}

/*
==============
Sentient_GetCentroid
==============
*/
void Sentient_GetCentroid( sentient_t *self, float *vCentroidOut )
{
	VectorCopy(self->ent->r.currentOrigin, vCentroidOut);

	if ( self->ent->actor )
	{
		vCentroidOut[2] += ( actorMaxs[2] - actorMins[2] ) * 0.5f + actorMins[2];
	}
	else
	{
		vCentroidOut[2] += ( playerMaxs[2] - playerMins[2] ) * 0.5f + playerMins[2];
	}
}

/*
==============
Sentient_GetEyePosition
==============
*/
void Sentient_GetEyePosition( const sentient_t *self, float *vEyePosOut )
{
	if ( self->ent->actor )
	{
		Actor_GetEyePosition(self->ent->actor, vEyePosOut);
	}
	else
	{
		G_GetPlayerViewOrigin(self->ent, vEyePosOut);
	}
}

/*
==============
Sentient_GetDebugEyePosition
==============
*/
void Sentient_GetDebugEyePosition( const sentient_t *self, float *vEyePosOut )
{
	if ( self->ent->actor )
	{
		Actor_GetDebugEyePosition(self->ent->actor, vEyePosOut);
	}
	else
	{
		G_GetPlayerViewOrigin(self->ent, vEyePosOut);
	}
}

/*
==============
Sentient_GetHeadHeight
==============
*/
float Sentient_GetHeadHeight( const sentient_t *self )
{
	if ( self->ent->actor )
	{
		return SENTIENT_ACTOR_HEAD_HEIGHT;
	}

	return playerMaxs[2] - 60.0f;
}

/*
==============
Sentient_UpdateActualChainPos
==============
*/
void Sentient_UpdateActualChainPos( sentient_t *self )
{
	vec3_t vOrigin;
	pathnode_t *node;

	if ( self->iActualChainPosTime == level.time )
	{
		return;
	}

	self->iActualChainPosTime = level.time;
	Sentient_GetOrigin(self, vOrigin);
	node = Path_FindChainPos(vOrigin, self->pActualChainPos);

	if ( node )
	{
		self->pActualChainPos = node;
	}
}

/*
==============
Sentient_NearestNode
==============
*/
pathnode_t *Sentient_NearestNode( sentient_t *self )
{
	pathnode_t *node;
	vec3_t vOrigin;
	pathsort_t nodes[64];
	int iNodeCount;

	if ( !self->bNearestNodeValid )
	{
		Sentient_GetOrigin(self, vOrigin);
		node = Path_NearestNodeNotCrossPlanes(vOrigin, nodes, -2, 192.0f, NULL, NULL, 0, &iNodeCount, NEAREST_NODE_DO_HEIGHT_CHECK);

		if ( node )
		{
			self->pNearestNode = node;
			self->bNearestNodeBad = false;
		}
		else
		{
			if ( iNodeCount )
			{
				self->pNearestNode = nodes[0].node;
			}

			self->bNearestNodeBad = true;
		}

		self->bNearestNodeValid = true;
	}

	return self->pNearestNode;
}

/*
==============
Sentient_NearestNodeSuppressed
==============
*/
pathnode_t *__fastcall Sentient_NearestNodeSuppressed( sentient_t *self, vec2_t *vNormal, float *fDist, int iPlaneCount )
{
	vec3_t vOrigin;
	pathsort_t nodes[64];
	int iNodeCount;

	Sentient_GetOrigin(self, vOrigin);

	return Path_NearestNodeNotCrossPlanes(vOrigin, nodes, -2, 192.0f, vNormal, fDist, iPlaneCount, &iNodeCount, NEAREST_NODE_DO_HEIGHT_CHECK);
}

/*
==============
Sentient_InvalidateNearestNode
==============
*/
void Sentient_InvalidateNearestNode( sentient_t *self )
{
	self->bNearestNodeValid = false;
}

/*
==============
Sentient_SetEnemy
==============
*/
void __fastcall Sentient_SetEnemy( sentient_t *self, sentient_t *enemy, qboolean bNotify )
{
	actor_t *actor;

	if ( bNotify && self->enemy && self->iEnemyNotifyTime && level.time >= self->iEnemyNotifyTime )
	{
		Actor_BroadcastTeamEvent(self, AI_EV_NEW_ENEMY);
		self->iEnemyNotifyTime = 0;
	}

	if ( self->enemy == enemy )
	{
		return;
	}

	if ( bNotify && self->enemy && self->iEnemyNotifyTime )
	{
		Actor_BroadcastTeamEvent(self, AI_EV_NEW_ENEMY);
		self->iEnemyNotifyTime = 0;
	}

	if ( self->enemy )
	{
		self->enemy->iAttackerCount--;
	}

	actor = self->ent->actor;

	if ( enemy )
	{
		enemy->iAttackerCount++;
		self->iEnemyNotifyTime = level.time + 1000;
	}
	else
	{
		self->iEnemyNotifyTime = 0;
	}

	self->enemy = enemy;

	if ( bNotify && Scr_IsSystemActive(1) )
	{
		Scr_Notify(self->ent, scr_const.enemy, 0);
	}

	if ( actor )
	{
		actor->iPotentialCoverNodeCount = 0;
		actor->iPotentialReacquireNodeCount = 0;
		actor->lastEnemySightPosValid = false;
		Actor_UpdateLastEnemySightPos(actor);
	}
}

/*
==============
Sentient_FirstSentient
==============
*/
sentient_t *Sentient_FirstSentient( int iTeamFlags )
{
	int i;

	for ( i = 0; i < (int)ARRAY_COUNT(g_sentients); i++ )
	{
		if ( level.sentients[i].inuse && iTeamFlags & 1 << level.sentients[i].eTeam )
		{
			return &level.sentients[i];
		}
	}

	return NULL;
}

/*
==============
Sentient_NextSentient
==============
*/
sentient_t *Sentient_NextSentient( sentient_t *pPrevSentient, int iTeamFlags )
{
	int i;

	for ( i = pPrevSentient - level.sentients + 1; i < (int)ARRAY_COUNT(g_sentients); i++ )
	{
		if ( level.sentients[i].inuse && iTeamFlags & 1 << level.sentients[i].eTeam )
		{
			return &level.sentients[i];
		}
	}

	return NULL;
}

/*
==============
Sentient_NameForTeam
==============
*/
const char *Sentient_NameForTeam( team_t eTeam )
{
	static const char *pszTeamName[] = { "invalid", "axis", "allies", "neutral", "dead" };

	return pszTeamName[eTeam];
}

/*
==============
Sentient_SetTeam
==============
*/
void Sentient_SetTeam( sentient_t *self, team_t eTeam )
{
	if ( self->eTeam != eTeam )
	{
		self->eTeam = eTeam;
	}
}

/*
==============
Sentient_ClaimNode
==============
*/
void Sentient_ClaimNode( sentient_t *self, pathnode_t *node )
{
	if ( self->pClaimedNode == node )
	{
		return;
	}

	if ( self->pClaimedNode )
	{
		Path_RelinquishNodeNow(self);
	}

	if ( !node )
	{
		return;
	}

	if ( node->constant.spawnflags & PNF_PRIORITY && level.time <= node->dynamic.iFreeTime )
	{
		Path_ForceClaimNode(node, self);
	}
	else
	{
		Path_ClaimNode(node, self);
	}
}

/*
==============
Sentient_NodeClaimRevoked
==============
*/
void Sentient_NodeClaimRevoked( sentient_t *self, pathnode_t *node )
{
	Actor_NodeClaimRevoked(self->ent->actor, 5000);
}

/*
==============
Sentient_StealClaimNode
==============
*/
void Sentient_StealClaimNode( sentient_t *self, sentient_t *other )
{
	pathnode_t *node;

	node = other->pClaimedNode;

	if ( node )
	{
		Path_ForceClaimNode(node, self);
	}
}

/*
==============
Sentient_BanNearNodes
==============
*/
void Sentient_BanNearNodes( sentient_t *self )
{
	pathsort_t nodes[64];
	int iNodeCount;
	team_t eTeam;
	int i;
	pathnode_t *pTestNode;
	pathnode_t *node;
	vec2_t vForward;
	vec2_t vOrigin;
	vec2_t delta;

	if ( level.time - self->banNodeTime < 0 )
	{
		return;
	}

	self->banNodeTime = level.time + 4950;
	node = self->pClaimedNode;

	if ( !node || !Path_IsValidClaimNode(node) )
	{
		return;
	}

	iNodeCount = Path_NodesInCylinder(node->constant.vOrigin, 80.0f, 80.0f, nodes, 64, NODE_MASK_COVER);
	eTeam = self->eTeam;
	Vector2Copy(node->constant.forward, vForward);
	Vector2Copy(node->constant.vOrigin, vOrigin);

	for ( i = 0; i < iNodeCount; i++ )
	{
		pTestNode = nodes[i].node;

		if ( !Path_IsValidClaimNode(pTestNode) || pTestNode->dynamic.iFreeTime == INT_MAX )
		{
			continue;
		}

		Vector2Subtract(vOrigin, pTestNode->constant.vOrigin, delta);
		Vec2Normalize(delta);

		if ( Dot2Product(vForward, delta) > -0.5f || Dot2Product(pTestNode->constant.forward, delta) < 0.5f )
		{
			continue;
		}

		Path_MarkNodeInvalid(pTestNode, eTeam);
	}
}

/*
==============
Sentient_UpdatePlayerTrail
==============
*/
void Sentient_UpdatePlayerTrail( gentity_t *ent )
{
	vec3_t vEyePosOut;

	if ( level.time - glob.lastTime <= g_playerTrailTime->current.integer )
	{
		return;
	}

	glob.lastTime = level.time;
	glob.lastSample = ( glob.lastSample + 1 ) % 2;
	Sentient_GetEyePosition(ent->sentient, vEyePosOut);
	VectorCopy(vEyePosOut, glob.playerTrail[glob.lastSample]);
	glob.sampleTime[glob.lastSample] = level.time;
}

/*
==============
Sentient_WriteGlob
==============
*/
void Sentient_WriteGlob( SaveGame *save )
{
	SaveMemory_SaveWrite(&glob, sizeof(glob), save);
}

/*
==============
Sentient_ReadGlob
==============
*/
void Sentient_ReadGlob( SaveGame *save )
{
	SaveMemory_LoadRead(&glob, sizeof(glob), save);
}

/*
==============
Sentient_GetTrailPos
==============
*/
void Sentient_GetTrailPos( sentient_t *self, float *pos, int *time )
{
	int index;

	if ( self->ent->client )
	{
		index = glob.lastSample - 1;

		if ( index < 0 )
		{
			index = 1;
		}

		VectorCopy(glob.playerTrail[index], pos);
		*time = glob.sampleTime[index];
		return;
	}

	Sentient_GetEyePosition(self, pos);
	*time = level.time;
}

/*
==============
G_InitSentients
==============
*/
void G_InitSentients()
{
	int i;

	memset(&glob, 0, sizeof(glob));

	for ( i = 0; i < (int)ARRAY_COUNT(g_sentients); i++ )
	{
		level.sentients[i].inuse = false;
	}
}

/*
==============
Sentient_NearestNodeDirty
==============
*/
bool Sentient_NearestNodeDirty( sentient_t *self, unsigned char originChanged )
{
	if ( originChanged )
	{
		self->originChanged = true;
	}

	if ( ( level.time + self->ent->s.number * 50 ) % 1000 )
	{
		return false;
	}

	if ( self->originChanged )
	{
		self->originChanged = false;
		return true;
	}

	return !self->pNearestNode || !self->pNearestNode->dynamic.wLinkCount;
}

/*
==============
Sentient_CalcEnemySqDist
==============
*/
float Sentient_CalcEnemySqDist( sentient_t *self )
{
	vec3_t vOrigin;
	vec3_t vEnemyOrigin;
	vec3_t vDelta;

	Sentient_GetOrigin(self, vOrigin);
	Sentient_GetOrigin(self->enemy, vEnemyOrigin);
	VectorSubtract(vEnemyOrigin, vOrigin, vDelta);

	return Vec3LengthSq(vDelta);
}
