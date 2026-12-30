#include "../qcommon/qcommon.h"
#include "../script/script_public.h"
#include "../server/server.h"
#include "g_local.h"

// Only the names ACTOR_* that the Mac build keeps are the original ones
extern const float actor_unusedFloat1;
extern const float actor_unusedFloat2;
extern const float actor_unusedFloat3;

static const float DEFAULT_FOV_DOT = 0.01f;
static const float DEFAULT_MAX_SIGHT_DIST = 8192.0f;
static const float NODE_FACING_ANGLE = 20.0f;
static const float DEFAULT_WALK_DIST = 128.0f;
static const float DEFAULT_INTERVAL = 96.0f;
static const float DEFAULT_GRENADE_AWARENESS = 0.33f;
const float actor_unusedFloat1 = 0.8f;
const float actor_unusedFloat2 = 0.8f;
static const float TURN_RATE = 0.4f;
static const float TURN_RATE_PRONE = 0.036f;
static const float DEFAULT_BADPLACE_AWARENESS = 0.75f;
const float actor_unusedFloat3 = 1.0f;
static const float DROP_TO_FLOOR_DIST = 128.0f;
static const float DODGE_MOVED_FRAC = 0.25f;
static const float DESIRED_CHAIN_POS_DIST_SQRD = 4096.0f;
const float ACTOR_EYE_OFFSET = 64.0f;
const int ACTOR_MAX_HEALTH = 100;
const float ACTOR_ASSUMED_PATH_SPEED = 190.0f;
const int ACTOR_TEAMMOVE_WAIT_TIME = 500;
static const float DODGE_SLOWDOWN = 0.75f;
static const float FACE_ENEMY_DIST_SQRD = 65536.0f;
static const float AT_GOAL_DIST = 30.0f;
static const float PLAYER_PUSH_TIME = 0.1f; // original name unknown
static const float ACTOR_PLAYER_PUSH_MIN_SPEED = 60.0f;

const vec3_t actorMins = { -15.0f, -15.0f, 0.0f };
const vec3_t actorMaxs = { 15.0f, 15.0f, 72.0f };

scr_anim_t g_animRoot;

actor_t *Actor_Alloc();
void Actor_SetDefaults( actor_t *self );
void Actor_InitMove( actor_t *self );
void Actor_InitPath( actor_t *self );
void Actor_GetAnimDeltas( actor_t *self, float *rotation, float *translation );
void __fastcall Actor_ChangeAngles( actor_t *self, float fPitch, float fYaw );
void Actor_UpdateLookAngles( actor_t *self );
void Actor_UpdateBodyAngle( actor_t *self );
void Actor_AddStationaryMoveHistory( actor_t *self );
static void __fastcall Actor_UpdateDesiredChainPosInternal( actor_t *self, sentient_t *pGoalSentient, int iFollowMin, int iFollowMax );

const ai_funcs_t AIFuncTable[AIS_COUNT] =
{
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	{ Actor_Exposed_Start, Actor_Exposed_Finish, Actor_Generic_Suspend, Actor_Exposed_Resume, Actor_Exposed_Think, Actor_Exposed_Touch, Actor_Generic_Pain },
	{ Actor_Turret_Start, Actor_Turret_Finish, Actor_Turret_Suspend, Actor_Generic_Resume, Actor_Turret_Think, Actor_Turret_Touch, Actor_Turret_Pain },
	{ Actor_Grenade_Start, Actor_Grenade_Finish, Actor_Grenade_Suspend, Actor_Grenade_Resume, Actor_Grenade_Think, Actor_Generic_Touch, Actor_Generic_Pain },
	{ Actor_BadPlace_Flee_Start, Actor_BadPlace_Flee_Finish, Actor_Generic_Suspend, Actor_Generic_Resume, Actor_BadPlace_Flee_Think, Actor_Generic_Touch, Actor_Generic_Pain },
	{ Actor_Death_Start, Actor_Generic_Finish, Actor_Generic_Suspend, Actor_Generic_Resume, Actor_Death_Think, Actor_Generic_Touch, Actor_Generic_Pain },
	{ Actor_Pain_Start, Actor_Pain_Finish, Actor_Generic_Suspend, Actor_Generic_Resume, Actor_Pain_Think, Actor_Generic_Touch, Actor_Generic_Pain },
	{ Actor_ScriptedAnim_Start, Actor_ScriptedAnim_Finish, Actor_Generic_Suspend, Actor_Generic_Resume, Actor_ScriptedAnim_Think, Actor_Generic_Touch, Actor_Generic_Pain },
	{ Actor_CustomAnim_Start, Actor_Generic_Finish, Actor_Generic_Suspend, Actor_Generic_Resume, Actor_CustomAnim_Think, Actor_Generic_Touch, Actor_Generic_Pain },
	{ Actor_Negotiation_Start, Actor_Generic_Finish, Actor_Generic_Suspend, Actor_Generic_Resume, Actor_Negotiation_Think, Actor_Generic_Touch, Actor_Generic_Pain }
};

// [previous command][next command]
static const ai_state_transition_t g_eSimplificationRules[4][4] =
{
	{ AIS_TRANSITION_CANONICAL, AIS_TRANSITION_CANONICAL, AIS_TRANSITION_CANONICAL, AIS_TRANSITION_CANONICAL },
	{ AIS_TRANSITION_CANONICAL, AIS_TRANSITION_SET, AIS_TRANSITION_CANONICAL, AIS_TRANSITION_POP },
	{ AIS_TRANSITION_CANONICAL, AIS_TRANSITION_SET, AIS_TRANSITION_CANONICAL, AIS_TRANSITION_NONE },
	{ AIS_TRANSITION_CANONICAL, AIS_TRANSITION_CANONICAL, AIS_TRANSITION_SET, AIS_TRANSITION_CANONICAL }
};

// states on the stack that refuse a push of this state
static const ai_state_t g_eSupercedingStates[AIS_PUSHABLE_LAST - AIS_PUSHABLE_FIRST + 1][4] =
{
	{ AIS_SCRIPTEDANIM, AIS_NEGOTIATION, AIS_INVALID, AIS_INVALID },
	{ AIS_INVALID, AIS_INVALID, AIS_INVALID, AIS_INVALID },
	{ AIS_PAIN, AIS_NEGOTIATION, AIS_INVALID, AIS_INVALID },
	{ AIS_SCRIPTEDANIM, AIS_INVALID, AIS_INVALID, AIS_INVALID }
};

// states on the stack that a push of this state removes
static const ai_state_t g_eSupercededStates[AIS_PUSHABLE_LAST - AIS_PUSHABLE_FIRST + 1][4] =
{
	{ AIS_PAIN, AIS_INVALID, AIS_INVALID, AIS_INVALID },
	{ AIS_PAIN, AIS_SCRIPTEDANIM, AIS_CUSTOMANIM, AIS_NEGOTIATION },
	{ AIS_PAIN, AIS_SCRIPTEDANIM, AIS_CUSTOMANIM, AIS_NEGOTIATION },
	{ AIS_PAIN, AIS_SCRIPTEDANIM, AIS_CUSTOMANIM, AIS_NEGOTIATION }
};

/*
==============
VisCache_Flush
==============
*/
void VisCache_Flush( vis_cache_t *pCache )
{
	*(int *)&pCache->bVisible = 0;
}

/*
==============
VisCache_Copy
==============
*/
void VisCache_Copy( vis_cache_t *pDstCache, const vis_cache_t *pSrcCache )
{
	*pDstCache = *pSrcCache;
}

/*
==============
VisCache_Update
==============
*/
void VisCache_Update( vis_cache_t *pCache, bool bVisible )
{
	pCache->bVisible = bVisible;
	pCache->iLastUpdateTime = level.time;

	if ( bVisible )
	{
		pCache->iLastVisTime = level.time;
	}
}

/*
==============
SentientInfo_Copy
==============
*/
void SentientInfo_Copy( sentient_info_t *pTo, const sentient_info_t *pFrom )
{
	pTo->iLastAttackMeTime = 0;
	pTo->attackTime = 0;
	pTo->lastKnownPosTime = pFrom->lastKnownPosTime;
	VectorCopy(pFrom->vLastKnownPos, pTo->vLastKnownPos);
	pTo->pLastKnownNode = pFrom->pLastKnownNode;
	VectorCopy(pFrom->vKnownFromPos, pTo->vKnownFromPos);
}

/*
==============
Actor_droptofloor
==============
*/
qboolean Actor_droptofloor( gentity_t *ent )
{
	vec3_t vEnd;
	vec3_t dropMins;
	vec3_t dropMaxs;
	trace_t trace;

	VectorCopy(ent->r.currentOrigin, vEnd);
	ent->r.currentOrigin[2] += 1.0f;
	vEnd[2] -= DROP_TO_FLOOR_DIST;

	VectorSet(dropMins, -15.0f, -15.0f, 0.0f);
	VectorSet(dropMaxs, 15.0f, 15.0f, 30.0f);

	G_TraceCapsule(&trace, ent->r.currentOrigin, dropMins, dropMaxs, vEnd, ENTITYNUM_NONE, MASK_ACTORSOLID);

	if ( trace.startsolid )
	{
		return qtrue;
	}

	Vec3Lerp(ent->r.currentOrigin, vEnd, trace.fraction, ent->r.currentOrigin);
	return qfalse;
}

/*
==============
SP_actor
==============
*/
qboolean SP_actor( gentity_t *ent )
{
	actor_t *actor;
	sentient_t *sentient;

	ent->model = 0;

	if ( !g_spawnai->current.boolean )
	{
		G_FreeEntity(ent);
		return qfalse;
	}

	if ( ent->spawnflags & 1 )
	{
		return SP_actor_spawner(ent);
	}

	Actor_droptofloor(ent);
	actor = Actor_Alloc();

	if ( !actor && (ent->spawnflags & 2) )
	{
		Actor_FreeExpendable();
		actor = Actor_Alloc();
	}

	if ( !actor )
	{
		G_FreeEntity(ent);
		return qfalse;
	}

	sentient = Sentient_Alloc();

	if ( !sentient )
	{
		actor->inuse = false;
		G_FreeEntity(ent);
		return qfalse;
	}

	ent->actor = actor;
	ent->sentient = sentient;
	ent->nextthink = 0;
	ent->handler = ENT_HANDLER_ACTOR;
	ent->r.svFlags |= SVF_BODY;
	ent->takedamage = qtrue;
	ent->maxHealth = ACTOR_MAX_HEALTH;
	ent->health = ACTOR_MAX_HEALTH;
	ent->flags |= FL_SUPPORTS_LINKTO | FL_SUPPORTS_ANIMSCRIPTED;
	VectorCopy(actorMins, ent->r.mins);
	VectorCopy(actorMaxs, ent->r.maxs);
	ent->clipmask = MASK_ACTORSOLID;
	ent->r.contents = CONTENTS_ACTOR;
	ent->s.eType = ET_ACTOR;
	G_SetOrigin(ent, ent->r.currentOrigin);

	actor->ent = ent;
	actor->sentient = sentient;
	Actor_InitMove(actor);
	Actor_InitPath(actor);

	actor->eAllowedStances = STANCE_ANY;
	actor->accuracy = 0.2f;
	actor->accuracyStationaryMod = 1.0f;
	actor->debugLastAccuracy = -6969.0f;
	actor->sideMove = 0;
	actor->missCount = 4;
	actor->bDropWeapon = qtrue;
	actor->bDrawOnCompass = qtrue;
	actor->iUseHintString = -1;

	Actor_SetDesiredAngles(&actor->CodeOrient, ent->r.currentAngles[0], ent->r.currentAngles[1]);
	G_SetAngle(ent, ent->r.currentAngles);
	Actor_SetLookAngles(actor, ent->r.currentAngles[0], ent->r.currentAngles[1]);
	Actor_ClearMoveHistory(actor);

	VectorCopy(ent->r.currentOrigin, actor->scriptGoal.pos);
	Actor_SetGoalRadius(&actor->scriptGoal, 0);
	Actor_SetGoalHeight(&actor->scriptGoal, 0);
	actor->codeGoal = actor->scriptGoal;
	Actor_ClearKeepClaimedNode(actor);

	sentient->ent = ent;
	sentient->eTeam = TEAM_NEUTRAL;
	sentient->iThreatBias = 0;
	VectorCopy(ent->r.currentOrigin, sentient->oldOrigin);

	G_InitActorProneInfo(actor);
	actor->fInvProneAnimLowPitch = 0;
	actor->fInvProneAnimHighPitch = 0;
	actor->fProneLastDiff = 0;

	Actor_InitLookAt(actor);
	SV_LinkEntity(ent);
	Sentient_NearestNode(sentient);

	return qtrue;
}

/*
==============
Actor_Alloc
==============
*/
actor_t *Actor_Alloc()
{
	int i;
	actor_t *actor;

	actor = level.actors;

	for ( i = 0; i < MAX_ACTORS; i++, actor++ )
	{
		if ( !actor->inuse )
		{
			memset(actor, 0, sizeof(*actor));
			actor->inuse = true;
			Actor_SetDefaults(actor);
			return actor;
		}
	}

	Com_DPrintf("Actor allocation failed\n");
	return NULL;
}

/*
==============
ActorCorpse_Free
==============
*/
void ActorCorpse_Free( gentity_t *ent )
{
	int actorCorpseIndex;

	actorCorpseIndex = G_GetActorCorpseIndex(ent);
	g_scr_data.actorCorpseInfo[actorCorpseIndex].entnum = -1;
}

/*
==============
Actor_Free
==============
*/
void Actor_Free( actor_t *actor )
{
	int i;
	int entnum;
	actor_t *other;
	gentity_t *ent;

	ent = actor->ent;
	Actor_StopUseTurret(actor);

	if ( Scr_IsSystemActive(1) )
	{
		Actor_KillAnimScript(actor);
	}

	if ( actor->pGrenade && actor->pGrenade->activator == ent && (actor->pGrenade->r.svFlags & SVF_NOCLIENT) )
	{
		G_FreeEntity(actor->pGrenade);
		actor->pGrenade = NULL;
	}

	Sentient_Dissociate(actor->sentient);
	entnum = ent->s.number;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		other = &level.actors[i];

		if ( !other->inuse )
		{
			continue;
		}

		if ( other->Path.wDodgeEntity == entnum )
		{
			other->Path.wDodgeEntity = ENTITYNUM_NONE;
		}

		if ( other->Physics.iHitEntnum == entnum )
		{
			other->Physics.iHitEntnum = ENTITYNUM_NONE;
		}

		if ( other->pCloseEnt == ent )
		{
			other->pCloseEnt = NULL;
		}

		if ( other->pPileUpActor == actor )
		{
			other->pPileUpActor = NULL;
			other->pPileUpEnt = NULL;
		}
	}

	ent->actor = NULL;
	Sentient_Free(actor->sentient);
	actor->sentient = NULL;
	Scr_FreeActorFields(actor);
	actor->inuse = false;
}

/*
==============
Actor_IsDeletable
==============
*/
qboolean Actor_IsDeletable( actor_t *actor )
{
	gentity_t *ent;

	ent = actor->ent;
	return !(ent->spawnflags & 4) && ent->s.number != level.currentEntityThink;
}

/*
==============
Actor_FreeExpendable
==============
*/
void Actor_FreeExpendable()
{
	actor_t *actor;
	actor_t *pExpendable;
	vec_t fDistSqrd;
	vec_t fMaxDistSqrd;
	vec_t fDot;
	vec3_t vRefPos;
	vec3_t vDelta;
	vec3_t vRefDir;
	gentity_t *player;

	if ( level.loading )
	{
		Com_Error(ERR_DROP, "\x15" "too many actors in bsp file");
	}

	player = G_Find(NULL, FOFS(classname), scr_const.player);
	Sentient_GetEyePosition(player->sentient, vRefPos);

	// farthest one that could spawn unseen
	fMaxDistSqrd = 0;
	pExpendable = NULL;

	for ( actor = Actor_FirstActor(-1); actor; actor = Actor_NextActor(actor, -1) )
	{
		if ( !Actor_IsDeletable(actor) )
		{
			continue;
		}

		VectorSubtract(actor->ent->r.currentOrigin, vRefPos, vDelta);
		fDistSqrd = Vec3LengthSq(vDelta);

		if ( fMaxDistSqrd < fDistSqrd && !PointCouldSeeSpawn(vRefPos, actor->ent->r.currentOrigin, player->s.number, actor->ent->s.number) )
		{
			fMaxDistSqrd = fDistSqrd;
			pExpendable = actor;
		}
	}

	if ( !pExpendable )
	{
		// farthest one behind the player
		G_GetPlayerViewDirection(player, vRefDir, NULL, NULL);

		for ( actor = Actor_FirstActor(-1); actor; actor = Actor_NextActor(actor, -1) )
		{
			if ( !Actor_IsDeletable(actor) )
			{
				continue;
			}

			VectorSubtract(actor->ent->r.currentOrigin, vRefPos, vDelta);

			if ( DotProduct(vRefDir, vDelta) >= 0 )
			{
				continue;
			}

			fDistSqrd = Vec3LengthSq(vDelta);

			if ( fMaxDistSqrd < fDistSqrd )
			{
				fMaxDistSqrd = fDistSqrd;
				pExpendable = actor;
			}
		}
	}

	if ( !pExpendable )
	{
		// farthest one more than 45 degrees off the view
		for ( actor = Actor_FirstActor(-1); actor; actor = Actor_NextActor(actor, -1) )
		{
			if ( !Actor_IsDeletable(actor) )
			{
				continue;
			}

			VectorSubtract(actor->ent->r.currentOrigin, vRefPos, vDelta);
			fDistSqrd = Vec3LengthSq(vDelta);

			if ( fMaxDistSqrd < fDistSqrd )
			{
				fDot = DotProduct(vRefDir, vDelta);

				if ( fDot * fDot >= fDistSqrd * 0.5f )
				{
					continue;
				}

				fMaxDistSqrd = fDistSqrd;
				pExpendable = actor;
			}
		}
	}

	if ( !pExpendable )
	{
		// farthest one
		G_GetPlayerViewDirection(player, vRefDir, NULL, NULL);

		for ( actor = Actor_FirstActor(-1); actor; actor = Actor_NextActor(actor, -1) )
		{
			if ( !Actor_IsDeletable(actor) )
			{
				continue;
			}

			VectorSubtract(actor->ent->r.currentOrigin, vRefPos, vDelta);
			fDistSqrd = Vec3LengthSq(vDelta);

			if ( fMaxDistSqrd <= fDistSqrd )
			{
				fMaxDistSqrd = fDistSqrd;
				pExpendable = actor;
			}
		}
	}

	if ( !pExpendable )
	{
		Com_Error(ERR_DROP, "\x15" "Tried to force spawning of an AI when all AI slots are used by undeletable AI\n");
	}

	Scr_Notify(pExpendable->ent, scr_const.death, 0);
	G_FreeEntity(pExpendable->ent);
}

/*
==============
G_InitActors
==============
*/
void G_InitActors()
{
	int i;

	g_animRoot = g_scr_data.generic_human.root;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		level.actors[i].inuse = false;
	}
}

/*
==============
G_GetActorIndex
==============
*/
int G_GetActorIndex( actor_t *actor )
{
	return actor - level.actors;
}

/*
==============
G_GetActorCorpseIndex
==============
*/
int G_GetActorCorpseIndex( gentity_t *ent )
{
	int entnum;
	int i;

	entnum = ent->s.number;

	for ( i = 0; i < MAX_ACTOR_CORPSES; i++ )
	{
		if ( g_scr_data.actorCorpseInfo[i].entnum == entnum )
		{
			return i;
		}
	}

	return 0;
}

/*
==============
G_GetFreeActorCorpseIndex
==============
*/
int G_GetFreeActorCorpseIndex()
{
	int i;
	gentity_t *ent;
	float distSq;
	vec3_t vRefDir;
	vec3_t vRefPos;
	vec3_t vDelta;
	float farthestBehindDistSq;
	int farthestBehindIndex;
	float farthest90DegreeDistSq;
	int farthest90DegreeIndex;
	float farthestDistSq;
	int farthestIndex;
	int bestIndex;
	float dot;

	farthestBehindDistSq = -1.0f;
	farthestBehindIndex = 0;
	farthest90DegreeDistSq = -1.0f;
	farthest90DegreeIndex = 0;
	farthestDistSq = -1.0f;
	farthestIndex = 0;

	ent = G_Find(NULL, FOFS(classname), scr_const.player);
	Sentient_GetEyePosition(ent->sentient, vRefPos);
	G_GetPlayerViewDirection(ent, vRefDir, NULL, NULL);

	for ( i = 0; i < level.actorCorpseCount; i++ )
	{
		if ( g_scr_data.actorCorpseInfo[i].entnum == -1 )
		{
			return i;
		}

		ent = &level.gentities[g_scr_data.actorCorpseInfo[i].entnum];
		VectorSubtract(ent->r.currentOrigin, vRefPos, vDelta);
		distSq = Vec3LengthSq(vDelta);
		dot = DotProduct(vDelta, vRefDir);

		if ( dot < 0 && farthestBehindDistSq < distSq )
		{
			farthestBehindDistSq = distSq;
			farthestBehindIndex = i;
		}

		if ( dot * dot <= distSq * 0.5f && farthest90DegreeDistSq < distSq )
		{
			farthest90DegreeDistSq = distSq;
			farthest90DegreeIndex = i;
		}

		if ( farthestDistSq < distSq )
		{
			farthestDistSq = distSq;
			farthestIndex = i;
		}
	}

	if ( farthestBehindDistSq != -1.0f )
	{
		bestIndex = farthestBehindIndex;
	}
	else if ( farthest90DegreeDistSq != -1.0f )
	{
		bestIndex = farthest90DegreeIndex;
	}
	else
	{
		bestIndex = farthestIndex;
	}

	G_FreeEntity(&level.gentities[g_scr_data.actorCorpseInfo[bestIndex].entnum]);
	g_scr_data.actorCorpseInfo[bestIndex].entnum = -1;

	return bestIndex;
}

/*
==============
G_GetActorAnimTree
==============
*/
XAnimTree_s *G_GetActorAnimTree( actor_t *actor )
{
	return g_scr_data.actorXAnimTrees[G_GetActorIndex(actor)];
}

/*
==============
G_AllocAnimClientTree
==============
*/
XAnimTree_s *G_AllocAnimClientTree()
{
	int i;

	for ( i = 0; i < ARRAY_COUNT(g_scr_data.actorXAnimClientTrees); i++ )
	{
		g_scr_data.actorFreeClientTree++;

		if ( g_scr_data.actorFreeClientTree == MAX_ACTOR_CLIENT_TREES )
		{
			g_scr_data.actorFreeClientTree = 0;
		}

		if ( !g_scr_data.actorXAnimClientTreesInuse[g_scr_data.actorFreeClientTree] )
		{
			g_scr_data.actorXAnimClientTreesInuse[g_scr_data.actorFreeClientTree] = true;
			return g_scr_data.actorXAnimClientTrees[g_scr_data.actorFreeClientTree];
		}
	}

	Com_Printf("G_AllocAnimClientTree: failed allocation\n");
	return NULL;
}

/*
==============
G_FreeAnimClientTree
==============
*/
void G_FreeAnimClientTree( XAnimTree_s *tree )
{
	int actorFreeClientTree;

	XAnimClearTree(tree);

	for ( actorFreeClientTree = 0; g_scr_data.actorXAnimClientTrees[actorFreeClientTree] != tree; actorFreeClientTree++ )
	{
	}

	g_scr_data.actorXAnimClientTreesInuse[actorFreeClientTree] = false;
}

/*
==============
G_GetActorCorpseAnimTree
==============
*/
XAnimTree_s *G_GetActorCorpseAnimTree( gentity_t *ent )
{
	return g_scr_data.actorCorpseInfo[G_GetActorCorpseIndex(ent)].tree;
}

/*
==============
G_GetActorCorpseIndexAnimTree
==============
*/
XAnimTree_s *G_GetActorCorpseIndexAnimTree( int index )
{
	return g_scr_data.actorCorpseInfo[index].tree;
}

/*
==============
Actor_SetSingleCorpseAngle
==============
*/
static float Actor_SetSingleCorpseAngle( const int iEntNum, const int iClipMask, const vec3_t vOrigin, const vec3_t vCenter, const vec3_t vDir, float *pfAngle )
{
	trace_t trace;
	vec3_t vStart;
	vec3_t vEnd;
	vec3_t vDelta;
	vec3_t vFront;
	vec3_t vBack;
	const vec3_t vMins = { -4.0f, -4.0f, 0.0f };
	const vec3_t vMaxs = { 4.0f, 4.0f, 8.0f };

	VectorCopy(vOrigin, vStart);
	vStart[2] += 30.0f;
	VectorMA(vStart, 10.9f, vDir, vEnd);
	G_TraceCapsule(&trace, vStart, vMins, vMaxs, vEnd, iEntNum, iClipMask);

	if ( trace.fraction == 0 )
	{
		*pfAngle = 0;
		return vCenter[2];
	}

	Vec3Lerp(vStart, vEnd, trace.fraction, vStart);
	VectorCopy(vStart, vEnd);
	vEnd[2] = vOrigin[2] - 30.0f;
	G_TraceCapsule(&trace, vStart, vMins, vMaxs, vEnd, iEntNum, iClipMask);

	if ( !trace.startsolid && trace.fraction < 1.0f )
	{
		Vec3Lerp(vStart, vEnd, trace.fraction, vFront);
	}
	else
	{
		VectorCopy(vCenter, vFront);
	}

	VectorCopy(vOrigin, vStart);
	vStart[2] += 30.0f;
	VectorMA(vStart, -10.9f, vDir, vEnd);
	G_TraceCapsule(&trace, vStart, vMins, vMaxs, vEnd, iEntNum, iClipMask);

	if ( trace.fraction == 0 )
	{
		*pfAngle = 0;
		return vCenter[2];
	}

	Vec3Lerp(vStart, vEnd, trace.fraction, vStart);
	VectorCopy(vStart, vEnd);
	vEnd[2] = vOrigin[2] - 30.0f;
	G_TraceCapsule(&trace, vStart, vMins, vMaxs, vEnd, iEntNum, iClipMask);

	if ( !trace.startsolid && trace.fraction < 1.0f )
	{
		Vec3Lerp(vStart, vEnd, trace.fraction, vBack);
	}
	else
	{
		VectorCopy(vCenter, vBack);
	}

	if ( VectorCompare(vFront, vBack) )
	{
		*pfAngle = 0;
	}
	else
	{
		VectorSubtract(vFront, vBack, vDelta);
		*pfAngle = AngleNormalize180(vectopitch(vDelta));
	}

	return (vFront[2] + vCenter[2] + vBack[2]) / 3.0f;
}

/*
==============
Actor_GetCorpseAngles
==============
*/
void Actor_GetCorpseAngles( int iEntNum, int iClipMask, const vec3_t vOrigin, const float fYaw, float *pfCorpsePitch, float *pfCorpseRoll, float *pfCorpseHeight )
{
	float fHeight;
	vec3_t vStart;
	vec3_t vEnd;
	vec3_t vForward;
	vec3_t vRight;

	VectorCopy(vOrigin, vStart);
	VectorCopy(vOrigin, vEnd);
	vStart[2] += 30.0f;
	vEnd[2] -= 30.0f;

	YawVectors(fYaw, vForward, vRight);
	fHeight = Actor_SetSingleCorpseAngle(iEntNum, iClipMask, vOrigin, vOrigin, vForward, pfCorpsePitch);

	if ( I_fabs(*pfCorpsePitch) < 30.0f )
	{
		fHeight = (Actor_SetSingleCorpseAngle(iEntNum, iClipMask, vOrigin, vOrigin, vRight, pfCorpseRoll) + fHeight) * 0.5f;
	}
	else
	{
		*pfCorpseRoll = 0;
	}

	if ( pfCorpseHeight )
	{
		fHeight -= vOrigin[2];

		if ( fHeight < 0 )
		{
			VectorCopy(vOrigin, vStart);
			VectorCopy(vOrigin, vEnd);
			vEnd[2] -= 1.0f;

			if ( G_TraceCapsuleComplete(vStart, actorMins, actorMaxs, vEnd, iEntNum, iClipMask) )
			{
				fHeight = 0;
			}
		}

		*pfCorpseHeight = fHeight;
	}
}

/*
==============
Actor_OrientCorpseToGround
==============
*/
void Actor_OrientCorpseToGround( gentity_t *self, qboolean bLerp )
{
	int iClipMask;
	actor_prone_info_t *pProneInfo;
	float fNewPitch;
	float fNewRoll;
	float fNewHeight;
	float delta;

	if ( self->s.eType == ET_ACTOR_CORPSE )
	{
		pProneInfo = &g_scr_data.actorCorpseInfo[G_GetActorCorpseIndex(self)].proneInfo;
	}
	else
	{
		pProneInfo = &self->actor->ProneInfo;
	}

	if ( !pProneInfo->bCorpseOrientation )
	{
		return;
	}

	iClipMask = self->clipmask & ~(CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY);

	if ( bLerp )
	{
		Actor_GetCorpseAngles(self->s.number, iClipMask, self->r.currentOrigin, self->r.currentAngles[1], &fNewPitch, &fNewRoll, &fNewHeight);

		delta = AngleSubtract(fNewPitch, pProneInfo->fBodyPitch);

		if ( I_fabs(delta) > 6.0f )
		{
			pProneInfo->fBodyPitch += FloatSign(delta) * 6.0f;
		}
		else
		{
			pProneInfo->fBodyPitch = fNewPitch;
		}

		delta = AngleSubtract(fNewRoll, pProneInfo->fBodyRoll);

		if ( I_fabs(delta) > 6.0f )
		{
			pProneInfo->fBodyRoll += FloatSign(delta) * 6.0f;
		}
		else
		{
			pProneInfo->fBodyRoll = fNewRoll;
		}

		delta = fNewHeight - pProneInfo->fBodyHeight;

		if ( I_fabs(delta) > 0.6f )
		{
			pProneInfo->fBodyHeight += FloatSign(delta) * 0.6f;
		}
		else
		{
			pProneInfo->fBodyHeight = fNewHeight;
		}
	}
	else
	{
		Actor_GetCorpseAngles(self->s.number, iClipMask, self->r.currentOrigin, self->r.currentAngles[1], &pProneInfo->fBodyPitch, &pProneInfo->fBodyRoll, &pProneInfo->fBodyHeight);
	}
}

/*
==============
Actor_BecomeCorpse
==============
*/
void Actor_BecomeCorpse( gentity_t *self )
{
	XAnimTree_s *tree;
	actor_t *actor;
	int actorIndex;
	int actorCorpseIndex;
	qboolean bWasProne;
	qboolean bOrient;
	actor_prone_info_t actorProneInfo;
	corpseInfo_t *corpseInfo;

	actor = self->actor;
	actorIndex = G_GetActorIndex(actor);
	bWasProne = BG_ActorIsProne(&actor->ProneInfo, level.time);
	actorProneInfo = actor->ProneInfo;
	bOrient = !bWasProne && actor->eAnimMode != AI_ANIM_NOPHYSICS && !self->tagInfo;

	Actor_Free(actor);

	self->handler = ENT_HANDLER_ACTOR_CORPSE;
	self->r.contents = CONTENTS_CORPSE;
	self->s.eType = ET_ACTOR_CORPSE;
	self->clipmask = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MONSTERCLIP | CONTENTS_UNKNOWN;
	self->physicsObject = qtrue;
	G_SetOrigin(self, self->r.currentOrigin);
	self->s.pos.trType = TR_GRAVITY_PAUSED;

	actorCorpseIndex = G_GetFreeActorCorpseIndex();
	tree = g_scr_data.actorXAnimTrees[actorIndex];
	corpseInfo = &g_scr_data.actorCorpseInfo[actorCorpseIndex];
	g_scr_data.actorXAnimTrees[actorIndex] = corpseInfo->tree;
	corpseInfo->tree = tree;
	corpseInfo->entnum = self->s.number;

	Scr_Notify(self, scr_const.death, 0);
	Scr_FreeEntityNum(self->s.number, 0);
	G_DObjUpdate(self);

	corpseInfo->proneInfo = actorProneInfo;

	if ( bOrient )
	{
		if ( !corpseInfo->proneInfo.bCorpseOrientation )
		{
			corpseInfo->proneInfo.bCorpseOrientation = true;
			corpseInfo->proneInfo.fBodyPitch = 0;
			corpseInfo->proneInfo.fBodyRoll = 0;
			corpseInfo->proneInfo.iProneTime = level.time;
			corpseInfo->proneInfo.prone = true;
			corpseInfo->proneInfo.iProneTrans = 500;
		}

		Actor_OrientCorpseToGround(self, qfalse);
	}

	SV_LinkEntity(self);
}

/*
==============
Actor_SetDefaultState
==============
*/
void Actor_SetDefaultState( actor_t *self )
{
	self->eState[0] = AIS_DEFAULT;
	self->eSimulatedState[0] = AIS_DEFAULT;
}

/*
==============
Actor_SetDefaults
==============
*/
void Actor_SetDefaults( actor_t *self )
{
	Actor_SetDefaultState(self);

	self->fovDot = DEFAULT_FOV_DOT;
	self->fMaxSightDistSqrd = DEFAULT_MAX_SIGHT_DIST * DEFAULT_MAX_SIGHT_DIST;
	self->eTraverseMode = AI_TRAVERSE_NOGRAVITY;
	self->CodeOrient.eMode = AI_ORIENT_DONT_CHANGE;
	self->ScriptOrient.eMode = AI_ORIENT_INVALID;
	self->iPacifistWait = 20000;
	self->iSuppressionWait = 5000;
	self->iFollowMin = -5;
	self->iFollowMax = -1;
	self->fWalkDist = DEFAULT_WALK_DIST;
	self->fInterval = DEFAULT_INTERVAL;
	self->grenadeAwareness = DEFAULT_GRENADE_AWARENESS;
	self->badPlaceAwareness = DEFAULT_BADPLACE_AWARENESS;
	self->goodShootPosValid = qfalse;
	self->desiredBodyYawTime = 0;
}

/*
==============
Actor_FinishSpawning
==============
*/
void Actor_FinishSpawning( actor_t *self )
{
	gentity_t *ent;
	scr_thread_t hThread;
	const char *classname;
	AITypeScript *typeScript;

	ent = self->ent;

	classname = SL_ConvertToString(ent->classname);
	classname += strlen("actor_");
	typeScript = (AITypeScript *)Hunk_FindDataForFile(0, classname);

	hThread = Scr_ExecEntThread(ent, typeScript->main, 0);
	Scr_FreeThread(hThread);
}

/*
==============
Actor_InitAnimScript
==============
*/
void Actor_InitAnimScript( actor_t *self )
{
	gentity_t *ent;
	scr_thread_t hThread;

	ent = self->ent;

	hThread = Scr_ExecEntThread(ent, g_scr_data.anim.init.func, 0);
	Scr_FreeThread(hThread);

	AIFuncTable[self->eState[0]].pfnStart(self, AIS_INVALID);

	ent->nextthink = level.time;
	ent->handler = ENT_HANDLER_ACTOR;
}

/*
==============
Actor_FinishSpawningAll
==============
*/
void Actor_FinishSpawningAll()
{
	actor_t *actor;
	gentity_t *ent;
	const char *classname;
	AITypeScript *typeScript;
	int i;
	scr_thread_t hThread;

	ent = g_entities;

	for ( i = 0; i < level.num_entities; i++, ent++ )
	{
		if ( !ent->r.inuse )
		{
			continue;
		}

		if ( ent->s.eType != ET_ACTOR && ent->s.eType != ET_ACTOR_SPAWNER )
		{
			continue;
		}

		classname = SL_ConvertToString(ent->classname);
		classname += strlen("actor_");
		typeScript = (AITypeScript *)Hunk_FindDataForFile(0, classname);

		if ( ent->s.eType == ET_ACTOR_SPAWNER )
		{
			hThread = Scr_ExecEntThread(ent, typeScript->spawner, 0);
			Scr_FreeThread(hThread);
		}

		if ( typeScript->precache )
		{
			hThread = Scr_ExecThread(typeScript->precache, 0);
			Scr_FreeThread(hThread);
			typeScript->precache = 0;
		}
	}

	for ( actor = Actor_FirstActor(-1); actor; actor = Actor_NextActor(actor, -1) )
	{
		ent = actor->ent;
		G_Find(NULL, FOFS(classname), scr_const.player);

		classname = SL_ConvertToString(ent->classname);
		classname += strlen("actor_");
		typeScript = (AITypeScript *)Hunk_FindDataForFile(0, classname);

		hThread = Scr_ExecEntThread(ent, typeScript->main, 0);
		Scr_FreeThread(hThread);
		Actor_InitAnimScript(actor);
	}
}

/*
==============
Actor_DissociateSentient
==============
*/
void Actor_DissociateSentient( actor_t *self, sentient_t *other, team_t eOtherTeam )
{
	VisCache_Flush(&self->sentientInfo[other - level.sentients].VisCache);
	Actor_DissociateSuppressor(self, other);

	if ( other == self->sentient->enemy )
	{
		Sentient_SetEnemy(self->sentient, NULL, qtrue);
	}

	if ( other == self->pFavoriteEnemy )
	{
		self->pFavoriteEnemy = NULL;
	}
}

/*
==============
Actor_DissociateEntity
==============
*/
void Actor_DissociateEntity( actor_t *self, gentity_t *other )
{
	if ( self->pTurret == other )
	{
		Actor_StopUseTurret(self);
	}

	if ( self->pGrenade == other )
	{
		self->pGrenade = NULL;
	}

	if ( self->scriptGoalEnt == other )
	{
		self->scriptGoalEnt = NULL;
	}
}

/*
==============
Actor_FirstActor
==============
*/
actor_t *Actor_FirstActor( const int iTeamFlags )
{
	int i;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		if ( level.actors[i].inuse && (iTeamFlags & (1 << level.actors[i].sentient->eTeam)) )
		{
			return &level.actors[i];
		}
	}

	return NULL;
}

/*
==============
Actor_NextActor
==============
*/
actor_t *Actor_NextActor( actor_t *pPrevActor, const int iTeamFlags )
{
	int i;

	for ( i = pPrevActor - level.actors + 1; i < MAX_ACTORS; i++ )
	{
		if ( level.actors[i].inuse && (iTeamFlags & (1 << level.actors[i].sentient->eTeam)) )
		{
			return &level.actors[i];
		}
	}

	return NULL;
}

/*
==============
Actor_StartState
==============
*/
bool Actor_StartState( actor_t *self, ai_state_t eState )
{
	if ( !self->iStateLevel )
	{
		self->iStateTime = level.time;
	}

	self->eState[self->iStateLevel] = eState;
	return AIFuncTable[eState].pfnStart(self, self->eState[self->iStateLevel]);
}

/*
==============
Actor_FinishState
==============
*/
void Actor_FinishState( actor_t *self, ai_state_t eNextState )
{
	AIFuncTable[self->eState[self->iStateLevel]].pfnFinish(self, eNextState);
}

/*
==============
Actor_SuspendState
==============
*/
void Actor_SuspendState( actor_t *self, ai_state_t eNextState )
{
	AIFuncTable[self->eState[self->iStateLevel]].pfnSuspend(self, eNextState);
}

/*
==============
Actor_GetNextPopedState
==============
*/
ai_state_t Actor_GetNextPopedState( actor_t *self )
{
	if ( self->iStateLevel > 0 )
	{
		return self->eState[self->iStateLevel - 1];
	}

	return AIS_DEFAULT;
}

/*
==============
Actor_ResumeState
==============
*/
bool Actor_ResumeState( actor_t *self, ai_state_t ePrevState )
{
	if ( !AIFuncTable[self->eState[self->iStateLevel]].pfnResume(self, ePrevState) )
	{
		Actor_FinishState(self, Actor_GetNextPopedState(self));
		return false;
	}

	return true;
}

/*
==============
Actor_StartDefaultState
==============
*/
void Actor_StartDefaultState( actor_t *self )
{
	Actor_StartState(self, AIS_DEFAULT);
}

/*
==============
Actor_ResumePopedState
==============
*/
void Actor_ResumePopedState( actor_t *self, ai_state_t eState )
{
	bool bResumed;

	do
	{
		if ( self->iStateLevel <= 0 )
		{
			Actor_StartDefaultState(self);
			return;
		}

		self->iStateLevel--;
		bResumed = Actor_ResumeState(self, eState);
		eState = self->eState[self->iStateLevel];
	}
	while ( !bResumed );
}

/*
==============
Actor_ThinkStateTransitions
==============
*/
void Actor_ThinkStateTransitions( actor_t *self )
{
	int i;
	ai_transition_cmd_t *cmd;

	for ( i = 0; i < self->iTransitionCount; i++ )
	{
		cmd = &self->StateTransitions[i];

		switch ( cmd->eTransition )
		{
		case AIS_TRANSITION_SET:
			Actor_FinishState(self, cmd->eState);

			if ( !Actor_StartState(self, cmd->eState) )
			{
				// started twice, as in the original
				Actor_StartDefaultState(self);
				Actor_StartDefaultState(self);
			}

			break;

		case AIS_TRANSITION_PUSH:
			Actor_SuspendState(self, cmd->eState);
			self->iStateLevel++;

			if ( !Actor_StartState(self, cmd->eState) )
			{
				Actor_ResumePopedState(self, cmd->eState);
			}

			break;

		case AIS_TRANSITION_POP:
			Actor_FinishState(self, self->eState[self->iStateLevel - 1]);
			Actor_ResumePopedState(self, self->eState[self->iStateLevel]);
			break;
		}
	}

	self->iTransitionCount = 0;
	self->iSimulatedStateLevel = self->iStateLevel;

	for ( i = 0; i <= self->iStateLevel; i++ )
	{
		self->eSimulatedState[i] = self->eState[i];
	}
}

/*
==============
Actor_NodeClaimRevoked
==============
*/
void Actor_NodeClaimRevoked( actor_t *self, int invalidTime )
{
	pathnode_t *node;

	node = self->sentient->pClaimedNode;

	if ( !node )
	{
		return;
	}

	if ( Actor_HasPath(self) && Actor_PointAt(self->Path.vFinalGoal, node->constant.vOrigin) )
	{
		Actor_ClearPath(self);
	}

	Path_MarkNodeInvalid(node, self->sentient->eTeam);
}

/*
==============
Actor_CheckClearNodeClaimCloseEnt
==============
*/
void Actor_CheckClearNodeClaimCloseEnt( actor_t *self )
{
	pathnode_t *pClaimedNode;

	pClaimedNode = self->sentient->pClaimedNode;

	if ( pClaimedNode && self->pCloseEnt && Actor_PointNearNode(self->pCloseEnt->r.currentOrigin, pClaimedNode) )
	{
		Actor_NodeClaimRevoked(self, 5000);
	}
}

/*
==============
Actor_KeepClaimedNode
==============
*/
bool Actor_KeepClaimedNode( actor_t *self )
{
	if ( self->keepClaimedNode )
	{
		return true;
	}
	else if ( !self->keepClaimedNodeInGoal )
	{
		return false;
	}
	else if ( self->sentient->pClaimedNode && Actor_PointAtGoal(self->sentient->pClaimedNode->constant.vOrigin, &self->codeGoal) )
	{
		return true;
	}
	else
	{
		self->keepClaimedNodeInGoal = false;
		return false;
	}
}

/*
==============
Actor_ClearKeepClaimedNode
==============
*/
void Actor_ClearKeepClaimedNode( actor_t *self )
{
	self->keepClaimedNode = false;
	self->keepClaimedNodeInGoal = false;
}

/*
==============
Actor_CheckNodeClaim
==============
*/
void Actor_CheckNodeClaim( actor_t *self )
{
	pathnode_t *node;
	pathnode_t *pClaimedNode;
	const vec_t *vPoint;

	if ( !self->Physics.bIsAlive || Actor_KeepClaimedNode(self) )
	{
		return;
	}

	if ( Actor_HasPath(self) )
	{
		vPoint = self->Path.vFinalGoal;
	}
	else
	{
		vPoint = self->ent->r.currentOrigin;
	}

	pClaimedNode = self->sentient->pClaimedNode;

	if ( pClaimedNode )
	{
		if ( Actor_PointNearNode(vPoint, pClaimedNode) || level.time < self->iTeamMoveWaitTime )
		{
			return;
		}

		Sentient_ClaimNode(self->sentient, NULL);
	}

	node = Sentient_NearestNode(self->sentient);

	if ( !node || (!Path_IsCoverNode(node) && !Path_IsValidClaimNode(node)) || !Actor_PointNearNode(vPoint, node) )
	{
		return;
	}

	if ( !Path_CanClaimNode(node, self->sentient) )
	{
		self->sentient->bNearestNodeValid = qfalse;
	}
	else
	{
		Sentient_ClaimNode(self->sentient, node);
	}
}

/*
==============
Actor_UpdateLastEnemySightPos
==============
*/
void Actor_UpdateLastEnemySightPos( actor_t *self )
{
	sentient_t *enemy;
	sentient_info_t *pInfo;

	enemy = self->sentient->enemy;

	if ( !enemy )
	{
		return;
	}

	pInfo = &self->sentientInfo[enemy - level.sentients];

	if ( pInfo->VisCache.bVisible && pInfo->VisCache.iLastVisTime == level.time )
	{
		self->lastEnemySightPosValid = true;
		Sentient_GetEyePosition(enemy, self->lastEnemySightPos);
	}
}

/*
==============
Actor_PreThink
==============
*/
void Actor_PreThink( actor_t *self )
{
	if ( self->preThinkTime == level.time )
	{
		return;
	}

	self->preThinkTime = level.time;

	if ( self->pFavoriteEnemy )
	{
		Actor_GetPerfectInfo(self, self->pFavoriteEnemy);
	}

	Actor_UpdateSight(self);
	Actor_UpdateThreat(self);
	Actor_UpdateLastEnemySightPos(self);
}

/*
==============
Actor_PostThink
==============
*/
void Actor_PostThink( actor_t *self )
{
	Actor_UpdateOriginAndAngles(self);
	Actor_CheckNodeClaim(self);
	Actor_CheckClearNodeClaimCloseEnt(self);
}

/*
==============
Actor_IsStateOnStack
==============
*/
qboolean Actor_IsStateOnStack( const actor_t *self, ai_state_t eState )
{
	int i;

	for ( i = 0; i <= self->iSimulatedStateLevel; i++ )
	{
		if ( self->eSimulatedState[i] == eState )
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
==============
Actor_PendingTransitionTo
==============
*/
qboolean Actor_PendingTransitionTo( actor_t *self, ai_state_t eState )
{
	int i;

	for ( i = 0; i < self->iTransitionCount; i++ )
	{
		if ( self->StateTransitions[i].eState == eState
			&& (self->StateTransitions[i].eTransition == AIS_TRANSITION_SET || self->StateTransitions[i].eTransition == AIS_TRANSITION_PUSH) )
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
==============
Actor_SimplifyStateTransitions
==============
*/
static void Actor_SimplifyStateTransitions( actor_t *self )
{
	ai_state_transition_t eTransition;

	while ( self->iTransitionCount >= 2 )
	{
		const ai_state_transition_t eCmd1 = self->StateTransitions[self->iTransitionCount - 2].eTransition;
		const ai_state_transition_t eCmd2 = self->StateTransitions[self->iTransitionCount - 1].eTransition;

		if ( !self->Physics.bIsAlive )
		{
			self->iTransitionCount = 1;
			return;
		}

		eTransition = g_eSimplificationRules[eCmd1][eCmd2];

		if ( eTransition == AIS_TRANSITION_CANONICAL )
		{
			return;
		}

		if ( eTransition == AIS_TRANSITION_NONE )
		{
			self->iTransitionCount -= 2;
		}
		else
		{
			self->StateTransitions[self->iTransitionCount - 2].eTransition = eTransition;
			self->StateTransitions[self->iTransitionCount - 2].eState = self->StateTransitions[self->iTransitionCount - 1].eState;
			self->iTransitionCount--;
		}
	}
}

/*
==============
Actor_AllowedToPushState
==============
*/
static qboolean Actor_AllowedToPushState( actor_t *self, ai_state_t eState )
{
	int i;
	int j;

	for ( i = 1; i <= self->iSimulatedStateLevel; i++ )
	{
		for ( j = 0; j < 4; j++ )
		{
			if ( self->eSimulatedState[i] == g_eSupercedingStates[eState - AIS_PUSHABLE_FIRST][j] )
			{
				return qfalse;
			}
		}
	}

	return qtrue;
}

/*
==============
Actor_PrepareToPushState
==============
*/
static void __fastcall Actor_PrepareToPushState( actor_t *self, ai_state_t eState )
{
	int i;
	int j;

	for ( i = 1; i <= self->iSimulatedStateLevel; i++ )
	{
		for ( j = 0; j < 4; j++ )
		{
			if ( self->eSimulatedState[i] == g_eSupercededStates[eState - AIS_PUSHABLE_FIRST][j] )
			{
				do
				{
					Actor_PopState(self);
				}
				while ( i <= self->iSimulatedStateLevel );

				return;
			}
		}
	}
}

/*
==============
Actor_SetState
==============
*/
void Actor_SetState( actor_t *self, ai_state_t eState )
{
	self->StateTransitions[self->iTransitionCount].eTransition = AIS_TRANSITION_SET;
	self->StateTransitions[self->iTransitionCount].eState = eState;
	self->iTransitionCount++;

	Actor_SimplifyStateTransitions(self);
	self->eSimulatedState[self->iSimulatedStateLevel] = eState;
}

/*
==============
Actor_PushState
==============
*/
qboolean Actor_PushState( actor_t *self, ai_state_t eState )
{
	if ( !Actor_AllowedToPushState(self, eState) )
	{
		return qfalse;
	}

	Actor_PrepareToPushState(self, eState);

	self->StateTransitions[self->iTransitionCount].eTransition = AIS_TRANSITION_PUSH;
	self->StateTransitions[self->iTransitionCount].eState = eState;
	self->iTransitionCount++;

	Actor_SimplifyStateTransitions(self);
	self->iSimulatedStateLevel++;
	self->eSimulatedState[self->iSimulatedStateLevel] = eState;

	return qtrue;
}

/*
==============
Actor_PopState
==============
*/
void Actor_PopState( actor_t *self )
{
	self->StateTransitions[self->iTransitionCount].eTransition = AIS_TRANSITION_POP;
	self->StateTransitions[self->iTransitionCount].eState = AIS_INVALID;
	self->iTransitionCount++;

	Actor_SimplifyStateTransitions(self);
	self->iSimulatedStateLevel--;
}

/*
==============
Actor_ForceState
==============
*/
void Actor_ForceState( actor_t *self, ai_state_t eState )
{
	while ( self->iStateLevel > 0 )
	{
		Actor_FinishState(self, eState);
		self->iStateLevel--;
	}

	self->iSimulatedStateLevel = 0;
	self->iTransitionCount = 0;
	Actor_SetState(self, eState);
}

/*
==============
Actor_UpdatePlayerPush
==============
*/
void __fastcall Actor_UpdatePlayerPush( actor_t *self, gentity_t *player )
{
	vec3_t mins, maxs;
	vec3_t vPosition;

	if ( self->bDontAvoidPlayer )
	{
		return;
	}

	if ( !(self->Physics.iTraceMask & CONTENTS_BODY) )
	{
		return;
	}

	if ( self->eState[self->iSimulatedStateLevel] == AIS_TURRET )
	{
		return;
	}

	if ( !((1 << self->sentient->eTeam) & ~(1 << Sentient_EnemyTeam(player->sentient->eTeam))) )
	{
		return;
	}

	VectorMA(player->r.currentOrigin, PLAYER_PUSH_TIME, player->client->ps.velocity, vPosition);
	VectorAdd(vPosition, player->client->ps.mins, mins);
	VectorAdd(vPosition, player->client->ps.maxs, maxs);

	if ( !SV_EntityContact(mins, maxs, self->ent) )
	{
		return;
	}

	if ( Actor_AtClaimNode(self) )
	{
		if ( player->client->playerMoved )
		{
			return;
		}

		Sentient_StealClaimNode(player->sentient, self->sentient);
	}

	self->pCloseEnt = player;
}

/*
==============
Actor_UpdateCloseEnt
==============
*/
void Actor_UpdateCloseEnt( actor_t *self )
{
	actor_t *closeActor;

	if ( self->pCloseEnt )
	{
		float fDistSqrd;

		closeActor = self->pCloseEnt->actor;
		fDistSqrd = Vec2DistanceSq(self->ent->r.currentOrigin, self->pCloseEnt->r.currentOrigin);

		if ( fDistSqrd >= 37.5f * 37.5f )
		{
			if ( closeActor && closeActor->pCloseEnt == self->ent )
			{
				closeActor->pCloseEnt = NULL;
			}

			self->pCloseEnt = NULL;
		}
		else if ( closeActor && closeActor->pPileUpEnt == self->ent )
		{
			self->pCloseEnt = NULL;
		}
	}

	if ( self->pCloseEnt != G_GetPlayer() )
	{
		Actor_UpdatePlayerPush(self, G_GetPlayer());
	}

	if ( self->pCloseEnt )
	{
		float fDistSqrd = Vec2DistanceSq(self->ent->r.currentOrigin, self->pCloseEnt->r.currentOrigin);

		if ( fDistSqrd >= 30.0f * 30.0f
			&& !self->pPileUpActor
			&& self->eAnimMode == AI_ANIM_MOVE_CODE
			&& Actor_HasPath(self) )
		{
			vec2_t vDelta;

			Vector2Subtract(self->ent->r.currentOrigin, self->pCloseEnt->r.currentOrigin, vDelta);

			if ( Dot2Product(self->Path.lookaheadDir, vDelta) > 0.0f )
			{
				self->pCloseEnt = NULL;
			}
		}
	}
}

/*
==============
Actor_CallThink
==============
*/
actor_think_result_t Actor_CallThink( actor_t *self )
{
	if ( self->iTransitionCount )
	{
		Actor_ThinkStateTransitions(self);
	}

	Actor_UpdateCloseEnt(self);
	return AIFuncTable[self->eState[self->iStateLevel]].pfnThink(self);
}

/*
==============
Actor_CheckGoalNotify
==============
*/
bool Actor_CheckGoalNotify( actor_t *self )
{
	pathnode_t *node;
	float fAngleDelta;

	if ( !Actor_PointAtGoal(self->ent->r.currentOrigin, &self->scriptGoal) )
	{
		return false;
	}

	if ( Actor_HasPath(self) && !Actor_PointAtGoal(self->Path.vFinalGoal, &self->scriptGoal) )
	{
		return false;
	}

	if ( self->ScriptOrient.eMode != AI_ORIENT_INVALID || self->CodeOrient.eMode != AI_ORIENT_TO_GOAL )
	{
		return true;
	}

	node = self->sentient->pClaimedNode;

	if ( !node || Path_IsCoverNode(node) || !Path_IsValidClaimNode(node) )
	{
		return true;
	}

	fAngleDelta = AngleSubtract(node->constant.fAngle, self->ent->r.currentAngles[YAW]);
	return fAngleDelta >= -NODE_FACING_ANGLE && fAngleDelta <= NODE_FACING_ANGLE;
}

/*
==============
Actor_CheckNotify
==============
*/
void Actor_CheckNotify( actor_t *self )
{
	if ( Actor_CheckGoalNotify(self) )
	{
		Scr_Notify(self->ent, scr_const.goal, 0);
	}
}

/*
==============
Actor_Think
==============
*/
void Actor_Think( gentity_t *self )
{
	actor_t *actor;
	actor_think_result_t eResult;
	bool originChanged;
	bool anglesChanged;

	if ( !g_ai->current.boolean )
	{
		self->nextthink = level.time + 50;
		return;
	}

	actor = self->actor;
	Actor_DecaySuppressionLines(actor);

	if ( actor->Physics.bIsAlive )
	{
		Actor_UpdatePileUp(actor);
	}

	do
	{
		eResult = Actor_CallThink(actor);
	}
	while ( eResult == ACTOR_THINK_REPEAT );

	originChanged = !VectorCompare(self->r.currentOrigin, actor->sentient->oldOrigin);
	VectorCopy(self->r.currentOrigin, actor->sentient->oldOrigin);
	self->s.pos.trType = TR_INTERPOLATE;
	VectorCopy(self->r.currentOrigin, self->s.pos.trBase);

	qboolean anglesSame = VectorCompare(self->r.currentAngles, self->s.apos.trBase);
	anglesChanged = originChanged || !anglesSame;
	self->s.apos.trType = TR_INTERPOLATE;
	VectorCopy(self->r.currentAngles, self->s.apos.trBase);

	if ( originChanged )
	{
		SV_LinkEntity(self);
		Actor_PostPhysics(&actor->Physics);
	}

	if ( Sentient_NearestNodeDirty(actor->sentient, originChanged) )
	{
		Sentient_InvalidateNearestNode(actor->sentient);
	}

	Sentient_BanNearNodes(actor->sentient);

	if ( BG_ActorIsProne(&actor->ProneInfo, level.time) )
	{
		if ( anglesChanged )
		{
			Actor_UpdateProneInformation(actor, qtrue);
		}
	}
	else
	{
		actor->Physics.prone = false;
	}

	Actor_UpdateLookAt(actor);

	if ( actor->bDelayedDeath && !Actor_InScriptedState(actor) )
	{
		G_Damage(self, NULL, NULL, NULL, self->r.currentOrigin, self->health + 1, 0, 0, HITLOC_HEAD);
	}

	if ( self->actor->Physics.bIsAlive )
	{
		G_DoTouchTriggers(self);
	}

	if ( eResult != ACTOR_THINK_MOVE_TO_BODY_QUEUE )
	{
		Actor_CheckNotify(actor);
	}
	else
	{
		Actor_BecomeCorpse(self);
	}

	self->nextthink = level.time + 50;
}

/*
==============
Actor_CorpseThink
==============
*/
void Actor_CorpseThink( gentity_t *self )
{
	self->nextthink = level.time + 50;

	if ( self->tagInfo )
	{
		G_GeneralLink(self);
	}
}

/*
==============
Actor_Touch
==============
*/
void Actor_Touch( gentity_t *self, gentity_t *other, qboolean bTouched )
{
	AIFuncTable[self->actor->eState[self->actor->iStateLevel]].pfnTouch(self->actor, other);
}

/*
==============
Actor_InScriptedState
==============
*/
bool Actor_InScriptedState( const actor_t *self )
{
	if ( Actor_IsStateOnStack(self, AIS_SCRIPTEDANIM) || Actor_IsStateOnStack(self, AIS_NEGOTIATION) )
	{
		return true;
	}

	return false;
}

/*
==============
Actor_CheckArmor
==============
*/
int Actor_CheckArmor( actor_t *self, int damage, int dflags )
{
	int iSavedDamage;

	iSavedDamage = 0;

	if ( damage >= self->ent->health && !self->bAllowDeath && Actor_InScriptedState(self) )
	{
		iSavedDamage = damage - self->ent->health + 1;
		self->bDelayedDeath = qtrue;
	}

	return iSavedDamage;
}

/*
==============
Actor_Pain
==============
*/
void Actor_Pain( gentity_t *self, gentity_t *pAttacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc )
{
	actor_t *actor;

	actor = self->actor;

	actor->iDamageTaken = iDamage;
	actor->iDamageYaw = (int)AngleNormalize180(vectoyaw(vDir) - self->r.currentAngles[YAW]);
	VectorCopy(vDir, actor->damageDir);
	Scr_SetString(&actor->damageHitLoc, G_GetHitLocationString(hitLoc));

	if ( pAttacker )
	{
		Scr_SetStringFromCharString(&actor->damageWeapon, BG_GetWeaponDef(pAttacker->s.weapon)->szInternalName);
	}

	AIFuncTable[actor->eState[actor->iStateLevel]].pfnPain(actor, pAttacker, iDamage, vPoint, iMod, vDir, hitLoc);

	self->sentient->attacker = pAttacker;

	if ( pAttacker->sentient )
	{
		Actor_WasAttackedBy(actor, pAttacker->sentient);
	}

	if ( Actor_PushState(actor, AIS_PAIN) )
	{
		Actor_KillAnimScript(actor);
	}
}

/*
==============
Actor_Die
==============
*/
void Actor_Die( gentity_t *self, gentity_t *pInflictor, gentity_t *pAttacker, int iDamage, int iMod, int iWeapon, const float *vDir, int hitLoc )
{
	actor_t *actor;

	actor = self->actor;

	if ( Actor_IsDying(actor) )
	{
		return;
	}

	actor->iDamageTaken = iDamage;
	VectorCopy(vDir, actor->damageDir);
	actor->iDamageYaw = (int)AngleNormalize180(vectoyaw(vDir) - self->r.currentAngles[YAW]);
	Scr_SetString(&actor->damageHitLoc, G_GetHitLocationString(hitLoc));

	if ( pInflictor )
	{
		Scr_SetStringFromCharString(&actor->damageWeapon, BG_GetWeaponDef(pInflictor->s.weapon)->szInternalName);
	}

	Actor_ForceState(actor, AIS_DEATH);

	actor->Physics.bIsAlive = qfalse;
	self->sentient->attacker = pAttacker;
	Scr_SetString(&self->targetname, 0);

	Actor_KillAnimScript(actor);
}

/*
==============
Actor_IsDying
==============
*/
bool Actor_IsDying( const actor_t *self )
{
	return self->eState[self->iStateLevel] == AIS_DEATH;
}

/*
==============
usingCodeGoal
==============
*/
qboolean usingCodeGoal( actor_t *self )
{
	return self->codeGoalSrc != AI_GOAL_SRC_SCRIPT_GOAL
		&& ( self->scriptGoalEnt || !VectorCompare(self->scriptGoal.pos, self->codeGoal.pos) || self->scriptGoal.radius != self->codeGoal.radius );
}

char *ai_orient_mode_text[AI_ORIENT_COUNT] =
{
	"ai_orient_invalid",
	"ai_orient_dont_change",
	"ai_orient_to_motion",
	"ai_orient_to_enemy",
	"ai_orient_to_enemy_or_motion",
	"ai_orient_to_enemy_or_motion_sidestep",
	"ai_orient_to_goal"
};

/*
==============
Actor_EntInfo
==============
*/
void Actor_EntInfo( gentity_t *self, float *source )
{
	static vec4_t colorTeam[TEAM_NUM_TEAMS] =
	{
		{ 1.0f, 1.0f, 1.0f, 1.0f },
		{ 1.0f, 0.4f, 0.4f, 1.0f },
		{ 0.5f, 0.5f, 1.0f, 1.0f },
		{ 0.0f, 1.0f, 0.0f, 1.0f },
		{ 0.5f, 0.5f, 0.5f, 1.0f }
	};
	static int endTime = 0;
	static int direction = 1;

	vec3_t xyz;
	vec3_t forward;
	actor_t *actor;
	sentient_t *enemy;
	const vec_t *color;
	bool drawLines;
	bool drawGoals;
	float dist;
	float fScale;
	const char *name;

	drawLines = true;
	drawGoals = false;

	if ( !SV_DObjExists(self) )
	{
		return;
	}

	if ( g_entinfo->current.integer == 3 )
	{
		drawLines = false;
	}

	if ( g_entinfo->current.integer == 4 || g_entinfo->current.integer == 5 )
	{
		drawLines = false;
		drawGoals = true;
	}

	actor = self->actor;
	Sentient_GetDebugEyePosition(actor->ent->sentient, xyz);

	if ( drawLines && self->sentient->enemy )
	{
		vis_cache_t *pCached;
		vec3_t vEnemyEye;

		enemy = self->sentient->enemy;
		pCached = &actor->sentientInfo[enemy - level.sentients].VisCache;

		if ( !pCached->bVisible )
		{
			color = colorRed;
		}
		else if ( level.time - pCached->iLastUpdateTime <= 250 )
		{
			color = colorGreen;
		}
		else
		{
			color = colorYellow;
		}

		Sentient_GetDebugEyePosition(enemy, vEnemyEye);
		G_DebugLine(xyz, vEnemyEye, color, qtrue, 0);
	}

	{
		vec3_t vDelta;

		VectorSubtract(source, self->r.currentOrigin, vDelta);
		dist = Vec3Length(vDelta);
	}

	if ( g_entinfo_maxdist->current.decimal > 0.0f && dist > g_entinfo_maxdist->current.decimal )
	{
		return;
	}

	fScale = G_GetEntInfoScale();
	fScale = fScale * dist * 0.0026041667f;

	if ( drawLines )
	{
		G_DebugBox(self->r.currentOrigin, self->r.mins, self->r.maxs, self->r.currentAngles[YAW], colorMagenta, qtrue, 0);
	}

	VectorCopy(actor->vEyeDir, forward);
	VectorMA(xyz, 48.0f, forward, forward);

	if ( drawLines )
	{
		G_DebugLine(xyz, forward, colorBlue, qtrue, 0);
	}

	{
		vec3_t goalYaw;

		YawVectors(actor->ScriptOrient.eMode != AI_ORIENT_INVALID ? actor->ScriptOrient.fDesiredBodyYaw : actor->CodeOrient.fDesiredBodyYaw, goalYaw, NULL);
		VectorMA(xyz, 48.0f, goalYaw, goalYaw);
		G_DebugLine(xyz, goalYaw, colorMagenta, qtrue, 0);

		YawVectors(actor->fDesiredBodyYaw, goalYaw, NULL);
		VectorMA(xyz, 48.0f, goalYaw, goalYaw);
		G_DebugLine(xyz, goalYaw, colorOrange, qtrue, 0);
	}

	if ( drawLines )
	{
		if ( actor->bDoLookAt || actor->fLookAtTurnAngle != 0.0f )
		{
			vec3_t vAngles;
			vec3_t vDebugTargetPosition;
			float fBaseYaw;

			fBaseYaw = self->r.currentAngles[YAW];
			{
				vec3_t vDelta;

				VectorSubtract(actor->vLookAtPos, xyz, vDelta);
				vectoangles(vDelta, vAngles);
			}

			vec4_t vColor;

			// where it should look
			Vector4Set(vColor, 1.0f, 1.0f, 0.25f, 0.5f);
			VectorCopy(actor->vLookAtPos, vDebugTargetPosition);
			vDebugTargetPosition[2] -= 2.0f;
			G_DebugLine(xyz, vDebugTargetPosition, vColor, qtrue, 0);

			// where it looks now
			vColor[3] = 0.75f;
			VectorSet(vDebugTargetPosition, 0.0f, AngleNormalize360(fBaseYaw - actor->fLookAtTurnAngle), 0.0f);
			AngleVectors(vDebugTargetPosition, forward, NULL, NULL);
			VectorMA(xyz, 20.0f, forward, vDebugTargetPosition);
			G_DebugLine(xyz, vDebugTargetPosition, vColor, qtrue, 0);

			// the two ends of the turn
			Vector4Set(vColor, 0.5f, 0.5f, 0.0f, 0.75f);
			VectorSet(vDebugTargetPosition, 0.0f, vAngles[YAW], 0.0f);
			AngleVectors(vDebugTargetPosition, forward, NULL, NULL);
			VectorMA(xyz, 20.0f, forward, vDebugTargetPosition);
			G_DebugLine(xyz, vDebugTargetPosition, vColor, qtrue, 0);

			VectorSet(vDebugTargetPosition, 0.0f, fBaseYaw, 0.0f);
			AngleVectors(vDebugTargetPosition, forward, NULL, NULL);
			VectorMA(xyz, 20.0f, forward, vDebugTargetPosition);
			G_DebugLine(xyz, vDebugTargetPosition, vColor, qtrue, 0);

			if ( AngleSubtract(fBaseYaw, vAngles[YAW]) > 0.0f )
			{
				G_DebugArc(xyz, 16.0f, vAngles[YAW], fBaseYaw, vColor, qtrue, 0);
			}
			else
			{
				G_DebugArc(xyz, 16.0f, fBaseYaw, vAngles[YAW], vColor, qtrue, 0);
			}
		}

		if ( actor->pGrenade )
		{
			G_DebugLine(xyz, actor->pGrenade->grenade.predictLandPos, colorOrange, qtrue, 0);
			G_DebugCircle(actor->pGrenade->grenade.predictLandPos, 8.0f, colorOrange, qfalse, qtrue, 0);
			G_DebugCircle(actor->pGrenade->grenade.predictLandPos, BG_GetWeaponDef(actor->pGrenade->s.weapon)->explosionRadius, colorOrange, qfalse, qtrue, 0);
		}
	}

	if ( drawLines || drawGoals )
	{
		vec4_t goalColor;
		vec3_t pos;
		float fact;

		// fade the goal lines in and out
		goalColor[3] = 1.0f;

		if ( level.time > endTime )
		{
			endTime = level.time + 1000;
			direction = !direction;
		}

		fact = (float)( endTime - level.time ) / 1000;

		if ( direction )
		{
			goalColor[2] = fact;
		}
		else
		{
			goalColor[2] = 1.0f - fact;
		}

		goalColor[1] = goalColor[2];
		goalColor[0] = goalColor[2];

		if ( !actor->scriptGoalEnt )
		{
			VectorCopy(actor->scriptGoal.pos, pos);
			pos[2] += 16.0f;

			if ( !actor->pDesiredChainPos )
			{
				G_DebugLine(xyz, pos, goalColor, qfalse, 0);
			}

			G_DebugCircle(pos, actor->scriptGoal.radius, goalColor, qfalse, qtrue, 0);
		}

		if ( usingCodeGoal(actor) )
		{
			VectorCopy(actor->codeGoal.pos, pos);
			pos[2] += 16.0f;
			G_DebugLine(xyz, pos, colorMagenta, qfalse, 0);

			if ( actor->codeGoalSrc == AI_GOAL_SRC_SCRIPT_ENTITY_GOAL )
			{
				VectorCopy4(colorBlue, goalColor);
			}
			else if ( actor->codeGoalSrc == AI_GOAL_SRC_FRIENDLY_CHAIN )
			{
				VectorCopy4(colorGreen, goalColor);
			}
			else if ( actor->codeGoalSrc == AI_GOAL_SRC_ENEMY )
			{
				VectorCopy4(colorMagenta, goalColor);
			}
			else
			{
				VectorCopy4(colorBlack, goalColor);
			}

			G_DebugCircle(pos, actor->codeGoal.radius, goalColor, qfalse, qtrue, 0);
		}

		if ( ai_showRegion->current.boolean && actor->codeGoal.volume )
		{
			Actor_DebugDrawNodesInVolume(actor);
		}

		if ( self->sentient->pClaimedNode && ai_showClaimedNode->current.boolean
			&& !ai_debugCoverSelection->current.boolean && !ai_debugThreatSelection->current.boolean )
		{
			vec3_t viewPos;

			CL_GetViewPos(viewPos);
			G_DebugLine(xyz, self->sentient->pClaimedNode->constant.vOrigin, colorBlue, qfalse, 0);
			Path_DrawDebugNode(viewPos, self->sentient->pClaimedNode);
		}

		if ( drawLines )
		{
			if ( self->sentient->pClaimedNode && actor->pDesiredChainPos )
			{
				G_DebugLine(xyz, actor->pDesiredChainPos->constant.vOrigin, colorYellow, qfalse, 0);
			}
			else if ( actor->pDesiredChainPos )
			{
				G_DebugLine(xyz, actor->pDesiredChainPos->constant.vOrigin, colorCyan, qfalse, 0);
			}
		}
	}

	if ( actor->sentient->eTeam >= 0 && actor->sentient->eTeam < ARRAY_COUNT( colorTeam ) )
	{
		color = colorTeam[actor->sentient->eTeam];
	}
	else
	{
		color = colorYellow;
	}

	if ( drawGoals )
	{
		xyz[2] += fScale * 12.0f * 0.5f;
		G_AddDebugString(xyz, color, fScale * 0.75f, va("%i", self->s.number));
		return;
	}

	xyz[2] += fScale * 12.0f * 10.0f;
	name = self->targetname ? SL_ConvertToString(self->targetname) : "<noname>";
	G_AddDebugString(xyz, color, fScale * 0.75f, va("%i : %s : %i", self->s.number, name, self->health));

	enemy = actor->sentient->enemy;
	{
		float enemyDist = 0.0f;

		if ( enemy )
		{
			vec3_t enemyPos;
			vec3_t myPos;
			vec3_t vDelta;

			Sentient_GetOrigin(actor->sentient, myPos);
			Sentient_GetOrigin(enemy, enemyPos);
			VectorSubtract(myPos, enemyPos, vDelta);
			enemyDist = Vec3Length(vDelta);
		}

		xyz[2] -= fScale * 12.0f;

		color = enemy ? colorRed : colorYellow;

		G_AddDebugString(xyz, color, fScale * 0.75f, va("%i : %s range: %.2f ac: %.2f %s %u", !enemy ? 0 : enemy->ent->s.number, !enemy ? "no enemy" : ( enemy->ent->targetname ? SL_ConvertToString(enemy->ent->targetname) : "<noname enemy>" ), enemyDist, actor->debugLastAccuracy, actor->missCount ? "MISS" : "HIT", actor->missCount ? actor->missCount : actor->hitCount));
	}

	xyz[2] -= fScale * 12.0f;
	G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("(%i)%i:%i = %s", actor->iStateLevel, actor->eState[actor->iStateLevel], actor->eSubState, actor->pszDebugInfo));

	xyz[2] -= fScale * 12.0f;
	name = actor->pAnimScriptFunc ? SL_ConvertToString(actor->pAnimScriptFunc->name) : "<none>";
	G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("script = %s  [%s]", name, SL_ConvertToString(actor->scriptState)));

	xyz[2] -= fScale * 12.0f;
	G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("<-  %s [%s]", SL_ConvertToString(actor->lastScriptState), SL_ConvertToString(actor->stateChangeReason)));

	xyz[2] -= fScale * 12.0f;

	if ( actor->ScriptOrient.eMode != AI_ORIENT_INVALID && actor->ScriptOrient.eMode != actor->CodeOrient.eMode )
	{
		color = colorRed;
	}
	else if ( actor->ScriptOrient.eMode != AI_ORIENT_INVALID )
	{
		color = colorYellow;
	}
	else
	{
		color = colorGreen;
	}

	if ( actor->ScriptOrient.eMode != AI_ORIENT_INVALID )
	{
		G_AddDebugString(xyz, color, fScale * 0.75f, va("%s %s animscript oriented", ai_orient_mode_text[actor->ScriptOrient.eMode], ai_orient_mode_text[actor->CodeOrient.eMode]));
	}
	else
	{
		G_AddDebugString(xyz, color, fScale * 0.75f, ai_orient_mode_text[actor->CodeOrient.eMode]);
	}

	if ( Actor_HasPath(actor) )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("has path"));
	}

	if ( Actor_HasPath(actor) && !Path_DistanceGreaterThan(&actor->Path, 128.0f) )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("minDistForceFaceEnemy"));
	}

	if ( Actor_IsSuppressed(actor) )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorRed, fScale * 0.75f, "Suppressed");
	}
	else if ( Actor_IsMoveSuppressed(actor) )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorRed, fScale * 0.75f, "Move Suppressed");
	}

	if ( actor->pPileUpActor )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("blockee: %d, blocker: %d", actor->pPileUpActor->ent->s.number, actor->pPileUpEnt->s.number));
	}

	if ( actor->pCloseEnt )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("close: %d", actor->pCloseEnt->s.number));
	}

	if ( actor->bDontAvoidPlayer )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorWhite, fScale * 0.75f, "dontavoidplayer");
	}

	if ( !(actor->Physics.iTraceMask & CONTENTS_BODY) )
	{
		xyz[2] -= fScale * 12.0f;
		G_AddDebugString(xyz, colorWhite, fScale * 0.75f, "pushPlayer");
	}

	xyz[2] -= fScale * 12.0f;
	G_AddDebugString(xyz, colorWhite, fScale * 0.75f, va("physics type %d anim mode %d", actor->Physics.ePhysicsType, actor->eAnimMode));
}

/*
==============
Actor_UpdateEyeInformation
==============
*/
static void Actor_UpdateEyeInformation( actor_t *self )
{
	vec3_t tagMat[4];

	if ( self->iEyeInfoTime == level.time )
	{
		return;
	}

	self->iEyeInfoTime = level.time;

	if ( G_DObjGetWorldTagMatrix(self->ent, scr_const.tag_eye, tagMat) )
	{
		VectorCopy(tagMat[3], self->vEyePos);
		Vector2Copy(tagMat[0], self->vEyeDir);
		Vec2Normalize(self->vEyeDir);
		self->vEyeDir[2] = 0.0f;
	}
	else
	{
		Com_Printf("Actor_UpdateEyeInformation: Actor dobj doesn't have TAG_EYE.\n");
		VectorCopy(self->ent->r.currentOrigin, self->vEyePos);
		self->vEyePos[2] += ACTOR_EYE_OFFSET;
		VectorCopy(self->vLookForward, self->vEyeDir);
	}
}

/*
==============
Actor_GetEyePosition
==============
*/
void Actor_GetEyePosition( actor_t *self, float *vEyePosOut )
{
	Actor_UpdateEyeInformation(self);
	VectorCopy(self->vEyePos, vEyePosOut);
}

/*
==============
Actor_GetDebugEyePosition

Does not refresh the eye position, so an old one far from the actor is replaced
==============
*/
void Actor_GetDebugEyePosition( actor_t *self, float *vEyePosOut )
{
	int i;

	VectorCopy(self->vEyePos, vEyePosOut);

	for ( i = 0; i < 3; i++ )
	{
		if ( vEyePosOut[i] < self->ent->r.absmin[i] - 32.0f || vEyePosOut[i] > self->ent->r.absmax[i] + 32.0f )
		{
			VectorCopy(self->ent->r.currentOrigin, vEyePosOut);
			vEyePosOut[2] += 56.0f;
			return;
		}
	}
}

/*
==============
Actor_GetEyeDirection
==============
*/
void Actor_GetEyeDirection( actor_t *self, float *vEyeDir )
{
	Actor_UpdateEyeInformation(self);
	VectorCopy(self->vEyeDir, vEyeDir);
}

/*
==============
Actor_GetEyeOffset
==============
*/
void Actor_GetEyeOffset( actor_t *self, float *vEyePosOut )
{
	VectorSet(vEyePosOut, 0.0f, 0.0f, ACTOR_EYE_OFFSET);
}

/*
==============
Actor_GetMuzzleInfo
==============
*/
qboolean __fastcall Actor_GetMuzzleInfo( actor_t *self, float *vOrigin, float *vForward )
{
	vec3_t tagMat[4];

	if ( self->iMuzzleInfoTime != level.time )
	{
		if ( !G_DObjGetWorldTagMatrix(self->ent, scr_const.tag_flash, tagMat) )
		{
			return qfalse;
		}

		self->iMuzzleInfoTime = level.time;
		VectorCopy(tagMat[3], self->vMuzzlePos);
		VectorCopy(tagMat[0], self->vMuzzleDir);
	}

	VectorCopy(self->vMuzzlePos, vOrigin);

	if ( vForward )
	{
		VectorCopy(self->vMuzzleDir, vForward);
	}

	return qtrue;
}

/*
==============
Actor_UpdateLastKnownPos
==============
*/
void Actor_UpdateLastKnownPos( actor_t *self, sentient_t *other )
{
	sentient_info_t *pInfo;

	pInfo = &self->sentientInfo[other - level.sentients];

	pInfo->lastKnownPosTime = level.time;
	Sentient_GetOrigin(other, pInfo->vLastKnownPos);
	pInfo->pLastKnownNode = other->pNearestNode;
	VectorCopy(self->ent->r.currentOrigin, pInfo->vKnownFromPos);
}

/*
==============
Actor_InitMove
==============
*/
void Actor_InitMove( actor_t *self )
{
	memset(&self->Physics, 0, sizeof(self->Physics));

	VectorClear(self->Physics.vOrigin);
	self->Physics.iEntNum = self->ent->s.number;
	self->Physics.ePhysicsType = AIPHYS_BAD;
	self->Physics.iMsec = 50;
	self->Physics.bIsAlive = qtrue;
	self->Physics.iTraceMask = MASK_ACTORSOLID;
	self->Physics.iHitEntnum = ENTITYNUM_NONE;
	self->Physics.groundEntNum = ENTITYNUM_WORLD;
	VectorCopy(self->ent->r.mins, self->Physics.vMins);
	VectorCopy(self->ent->r.maxs, self->Physics.vMaxs);
}

/*
==============
Actor_IsDodgeEntity
==============
*/
qboolean Actor_IsDodgeEntity( actor_t *self, int entnum )
{
	gentity_t *ent;

	ent = &level.gentities[entnum];

	if ( ent->sentient )
	{
		return level.time < self->iTeamMoveDodgeTime;
	}

	if ( ent->flags & FL_OBSTACLE )
	{
		return qfalse;
	}

	return self->Path.iPathTime > ent->iDisconnectTime;
}

/*
==============
Actor_PhysicsAndDodge

Moves along the path. After a hit on something that can be walked around, tries twice to slide past it
==============
*/
static qboolean Actor_PhysicsAndDodge( actor_t *self )
{
	vec3_t vVelocity;
	unsigned short groundEntNum;
	qboolean bHasGroundPlane;
	float groundplaneSlope;
	int iFootstepTimer;
	int iHitEntnum;
	int iDodgeEntity;
	float *pathDir;
	float length;
	qboolean bDoFailsafe;
	int newFlags;
	int oldFlags;
	int oldPathLen;
	float *firstPoint;
	vec2_t vDelta;
	vec3_t wish;
	float wishLen;

	VectorCopy(self->Physics.vVelocity, vVelocity);
	groundEntNum = self->Physics.groundEntNum;
	bHasGroundPlane = self->Physics.bHasGroundPlane;
	groundplaneSlope = self->Physics.groundplaneSlope;
	iFootstepTimer = self->Physics.iFootstepTimer;
	VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

	if ( !Actor_Physics(&self->Physics) )
	{
		self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
		return qfalse;
	}

	if ( self->Physics.iHitEntnum == ENTITYNUM_NONE )
	{
		self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
		return qtrue;
	}

	newFlags = 0;
	iHitEntnum = self->Physics.iHitEntnum;

	if ( !self->Physics.bStuck && Actor_IsDodgeEntity(self, iHitEntnum) && Path_IsTrimmed(&self->Path) )
	{
		firstPoint = self->Path.vCurrPoint;
		pathDir = self->Path.pts[self->Path.wPathLen - 2].fDir2D;

		Vector2Subtract(firstPoint, self->Physics.vHitOrigin, vDelta);
		Vec2Normalize(self->Physics.vHitNormal);
		length = Vec2Length(self->Physics.vWishDelta) * DODGE_SLOWDOWN;

		if ( vDelta[0] * pathDir[1] >= vDelta[1] * pathDir[0] )
		{
			if ( !(self->ent->flags & FL_DODGE_LEFT) )
			{
				self->Physics.vWishDelta[0] = -self->Physics.vHitNormal[1] * length;
				self->Physics.vWishDelta[1] = self->Physics.vHitNormal[0] * length;
			}
			else
			{
				self->Physics.vWishDelta[0] += -self->Physics.vHitNormal[1] * length * 0.33f;
				self->Physics.vWishDelta[1] += self->Physics.vHitNormal[0] * length * 0.33f;
			}
			newFlags = FL_DODGE_RIGHT;
		}
		else
		{
			if ( !(self->ent->flags & FL_DODGE_RIGHT) )
			{
				self->Physics.vWishDelta[0] = self->Physics.vHitNormal[1] * length;
				self->Physics.vWishDelta[1] = -self->Physics.vHitNormal[0] * length;
			}
			else
			{
				self->Physics.vWishDelta[0] += self->Physics.vHitNormal[1] * length * 0.33f;
				self->Physics.vWishDelta[1] += -self->Physics.vHitNormal[0] * length * 0.33f;
			}
			newFlags = FL_DODGE_LEFT;
		}

		VectorCopy(vVelocity, self->Physics.vVelocity);
		self->Physics.groundEntNum = groundEntNum;
		self->Physics.bHasGroundPlane = bHasGroundPlane;
		self->Physics.groundplaneSlope = groundplaneSlope;
		self->Physics.iFootstepTimer = iFootstepTimer;
		VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

		if ( !Actor_Physics(&self->Physics) )
		{
			self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
			return qfalse;
		}

		if ( !self->Physics.bStuck && Actor_IsDodgeEntity(self, self->Physics.iHitEntnum) )
		{
			Vector2Subtract(firstPoint, self->Physics.vHitOrigin, vDelta);
			Vec2Normalize(self->Physics.vHitNormal);
			length *= DODGE_SLOWDOWN;

			if ( vDelta[0] * pathDir[1] >= vDelta[1] * pathDir[0] )
			{
				if ( !(self->ent->flags & FL_DODGE_LEFT) )
				{
					self->Physics.vWishDelta[0] = -self->Physics.vHitNormal[1] * length;
					self->Physics.vWishDelta[1] = self->Physics.vHitNormal[0] * length;
				}
				else
				{
					self->Physics.vWishDelta[0] += -self->Physics.vHitNormal[1] * length * 0.33f;
					self->Physics.vWishDelta[1] += self->Physics.vHitNormal[0] * length * 0.33f;
				}
				newFlags = FL_DODGE_RIGHT;
			}
			else
			{
				if ( !(self->ent->flags & FL_DODGE_RIGHT) )
				{
					self->Physics.vWishDelta[0] = self->Physics.vHitNormal[1] * length;
					self->Physics.vWishDelta[1] = -self->Physics.vHitNormal[0] * length;
				}
				else
				{
					self->Physics.vWishDelta[0] += self->Physics.vHitNormal[1] * length * 0.33f;
					self->Physics.vWishDelta[1] += -self->Physics.vHitNormal[0] * length * 0.33f;
				}
				newFlags = FL_DODGE_LEFT;
			}

			VectorCopy(vVelocity, self->Physics.vVelocity);
			self->Physics.groundEntNum = groundEntNum;
			self->Physics.bHasGroundPlane = bHasGroundPlane;
			self->Physics.groundplaneSlope = groundplaneSlope;
			self->Physics.iFootstepTimer = iFootstepTimer;
			VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

			if ( !Actor_Physics(&self->Physics) )
			{
				self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
				return qfalse;
			}
		}
	}

	oldFlags = self->ent->flags & (FL_DODGE_LEFT | FL_DODGE_RIGHT);

	if ( oldFlags )
	{
		bDoFailsafe = newFlags && newFlags != oldFlags;
		self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
	}
	else
	{
		bDoFailsafe = qfalse;
	}

	self->ent->flags |= newFlags;

	if ( self->Physics.iHitEntnum != ENTITYNUM_NONE )
	{
		iDodgeEntity = self->Physics.iHitEntnum;

		if ( !bDoFailsafe )
		{
			bDoFailsafe = Path_FailedLookahead(&self->Path);

			if ( !bDoFailsafe )
			{
				wishLen = Vec2NormalizeTo(self->Physics.vWishDelta, wish);
				Vector2Subtract(self->Physics.vOrigin, self->ent->r.currentOrigin, vDelta);
				bDoFailsafe = Dot2Product(vDelta, wish) < wishLen * DODGE_MOVED_FRAC;
			}
		}

		if ( !level.gentities[iHitEntnum].sentient && !level.gentities[iDodgeEntity].sentient )
		{
			if ( bDoFailsafe )
			{
				oldPathLen = self->Path.wPathLen;
				Actor_RecalcPath(self);

				if ( oldPathLen == self->Path.wPathLen )
				{
					return qfalse;
				}
			}
		}
		else
		{
			self->Path.wDodgeEntity = level.gentities[iHitEntnum].sentient ? iHitEntnum : iDodgeEntity;

			if ( !self->Path.wDodgeCount )
			{
				self->Path.wDodgeCount = -1;
			}

			if ( bDoFailsafe )
			{
				if ( !level.gentities[iHitEntnum].sentient )
				{
					return qtrue;
				}
			}
			else
			{
				self->Physics.iHitEntnum = ENTITYNUM_NONE;
				return qtrue;
			}
		}
	}

	self->Physics.iHitEntnum = iHitEntnum;
	return qtrue;
}

/*
==============
Actor_AtDifferentElevation
==============
*/
static qboolean Actor_AtDifferentElevation( const float *vOrgSelf, const float *vOrgOther )
{
	return I_fabs(vOrgSelf[2] - vOrgOther[2]) >= 80.0f;
}

/*
==============
Actor_MoveAwayNoWorse

False if the new position is too close to another actor that was not close before. That actor then has to move away too
==============
*/
static qboolean Actor_MoveAwayNoWorse( actor_t *self )
{
	int i;
	actor_t *other;
	qboolean bResult;

	bResult = qtrue;

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		other = &level.actors[i];

		if ( !other->inuse || other == self || other->ent == self->pCloseEnt )
		{
			continue;
		}

		if ( Vec2DistanceSq(self->Physics.vOrigin, other->ent->r.currentOrigin) >= Square(30.0f) )
		{
			continue;
		}

		if ( Vec2DistanceSq(self->ent->r.currentOrigin, other->ent->r.currentOrigin) < Square(30.0f) )
		{
			continue;
		}

		if ( Actor_AtDifferentElevation(self->ent->r.currentOrigin, other->ent->r.currentOrigin) )
		{
			continue;
		}

		if ( !other->pCloseEnt && !Actor_AtClaimNode(other) )
		{
			other->pCloseEnt = self->ent;
		}

		bResult = qfalse;
	}

	return bResult;
}

/*
==============
Actor_CalcultatePlayerPushDelta

The push is sideways to the move of the player, to the side the actor is on
==============
*/
static float Actor_CalcultatePlayerPushDelta( const actor_t *self, const gentity_t *pusher, float *pushDir )
{
	vec2_t vDelta;
	vec2_t moveDir;
	vec3_t viewDir;
	float speed;
	float push;

	Vector2Subtract(self->ent->r.currentOrigin, pusher->r.currentOrigin, vDelta);
	speed = Vec2NormalizeTo(pusher->client->ps.velocity, moveDir);

	if ( speed == 0.0f )
	{
		G_GetPlayerViewDirection(pusher, viewDir, NULL, NULL);
		Vec2NormalizeTo(viewDir, moveDir);
	}

	pushDir[0] = moveDir[1];
	pushDir[1] = -moveDir[0];

	if ( Dot2Product(vDelta, pushDir) < 0.0f )
	{
		pushDir[0] = -moveDir[1];
		pushDir[1] = moveDir[0];
	}

	if ( speed < ACTOR_PLAYER_PUSH_MIN_SPEED )
	{
		speed = ACTOR_PLAYER_PUSH_MIN_SPEED;
	}

	push = speed * 0.05f;
	return push;
}

/*
==============
Actor_PhysicsMoveAway

Moves out of the way of the entity that is too close
==============
*/
static qboolean Actor_PhysicsMoveAway( actor_t *self )
{
	gentity_t *other;
	vec3_t vVelocity;
	unsigned short groundEntNum;
	qboolean bHasGroundPlane;
	float groundplaneSlope;
	int iFootstepTimer;
	float distance;
	float distanceSqrd;
	vec2_t vDelta;
	int newFlags;
	float length;
	float lengthSqrd;
	vec2_t rotation;
	vec3_t translation;

	other = self->pCloseEnt;

	VectorCopy(self->Physics.vVelocity, vVelocity);
	groundEntNum = self->Physics.groundEntNum;
	bHasGroundPlane = self->Physics.bHasGroundPlane;
	groundplaneSlope = self->Physics.groundplaneSlope;
	iFootstepTimer = self->Physics.iFootstepTimer;
	VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

	if ( !other->client )
	{
		Vector2Subtract(self->Physics.vOrigin, other->r.currentOrigin, vDelta);
		distance = Vec2Normalize(vDelta);

		if ( distance == 0.0f )
		{
			vDelta[0] = G_crandom();
			vDelta[1] = G_crandom();
			Vec2Normalize(vDelta);
		}

		distanceSqrd = distance * distance;
		Actor_GetAnimDeltas(self, rotation, translation);
		lengthSqrd = Dot2Product(translation, translation);
		if ( lengthSqrd < Square(30.0f * 50 * 0.001f) )
		{
			lengthSqrd = Square(30.0f * 50 * 0.001f);
		}
		length = sqrtf(lengthSqrd);
	}
	else
	{
		distanceSqrd = Vec2DistanceSq(self->Physics.vOrigin, other->r.currentOrigin);
		length = Actor_CalcultatePlayerPushDelta(self, other, vDelta);
		lengthSqrd = length * length;
	}

	self->Physics.vWishDelta[0] = length * vDelta[0];
	self->Physics.vWishDelta[1] = length * vDelta[1];

	if ( !Actor_Physics(&self->Physics) )
	{
		self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
		return qfalse;
	}

	if ( distanceSqrd < Vec2DistanceSq(self->Physics.vOrigin, other->r.currentOrigin)
		&& Vec2DistanceSq(self->Physics.vOrigin, self->ent->r.currentOrigin) > lengthSqrd * 0.25f
		&& Actor_MoveAwayNoWorse(self) )
	{
		self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
		return qtrue;
	}

	if ( self->Physics.groundEntNum == ENTITYNUM_NONE )
	{
		return qtrue;
	}

	if ( self->Physics.iHitEntnum != ENTITYNUM_NONE )
	{
		Vec2Normalize(self->Physics.vHitNormal);
		length *= DODGE_SLOWDOWN;

		if ( vDelta[1] * self->Physics.vHitNormal[0] >= vDelta[0] * self->Physics.vHitNormal[1] )
		{
			if ( !(self->ent->flags & FL_DODGE_LEFT) )
			{
				self->Physics.vWishDelta[0] = -self->Physics.vHitNormal[1] * length;
				self->Physics.vWishDelta[1] = self->Physics.vHitNormal[0] * length;
			}
			else
			{
				self->Physics.vWishDelta[0] += -self->Physics.vHitNormal[1] * length * 0.33f;
				self->Physics.vWishDelta[1] += self->Physics.vHitNormal[0] * length * 0.33f;
			}

			newFlags = FL_DODGE_RIGHT;
		}
		else
		{
			if ( !(self->ent->flags & FL_DODGE_RIGHT) )
			{
				self->Physics.vWishDelta[0] = self->Physics.vHitNormal[1] * length;
				self->Physics.vWishDelta[1] = -self->Physics.vHitNormal[0] * length;
			}
			else
			{
				self->Physics.vWishDelta[0] += self->Physics.vHitNormal[1] * length * 0.33f;
				self->Physics.vWishDelta[1] += -self->Physics.vHitNormal[0] * length * 0.33f;
			}

			newFlags = FL_DODGE_LEFT;
		}

		VectorCopy(vVelocity, self->Physics.vVelocity);
		self->Physics.groundEntNum = groundEntNum;
		self->Physics.bHasGroundPlane = bHasGroundPlane;
		self->Physics.groundplaneSlope = groundplaneSlope;
		self->Physics.iFootstepTimer = iFootstepTimer;
		VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

		if ( !Actor_Physics(&self->Physics) )
		{
			self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
			return qfalse;
		}

		if ( distanceSqrd < Vec2DistanceSq(self->Physics.vOrigin, other->r.currentOrigin)
			&& Vec2DistanceSq(self->Physics.vOrigin, self->ent->r.currentOrigin) > lengthSqrd * (Square(0.75f) * 0.25f)
			&& Actor_MoveAwayNoWorse(self) )
		{
			self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
			self->ent->flags |= newFlags;
			return qtrue;
		}

		if ( self->Physics.iHitEntnum != ENTITYNUM_NONE )
		{
			Vec2Normalize(self->Physics.vHitNormal);
			length *= DODGE_SLOWDOWN;

			if ( vDelta[1] * self->Physics.vHitNormal[0] >= vDelta[0] * self->Physics.vHitNormal[1] )
			{
				if ( !(self->ent->flags & FL_DODGE_LEFT) )
				{
					self->Physics.vWishDelta[0] = -self->Physics.vHitNormal[1] * length;
					self->Physics.vWishDelta[1] = self->Physics.vHitNormal[0] * length;
				}
				else
				{
					self->Physics.vWishDelta[0] += -self->Physics.vHitNormal[1] * length * 0.33f;
					self->Physics.vWishDelta[1] += self->Physics.vHitNormal[0] * length * 0.33f;
				}

				newFlags = FL_DODGE_RIGHT;
			}
			else
			{
				if ( !(self->ent->flags & FL_DODGE_RIGHT) )
				{
					self->Physics.vWishDelta[0] = self->Physics.vHitNormal[1] * length;
					self->Physics.vWishDelta[1] = -self->Physics.vHitNormal[0] * length;
				}
				else
				{
					self->Physics.vWishDelta[0] += self->Physics.vHitNormal[1] * length * 0.33f;
					self->Physics.vWishDelta[1] += -self->Physics.vHitNormal[0] * length * 0.33f;
				}

				newFlags = FL_DODGE_LEFT;
			}

			VectorCopy(vVelocity, self->Physics.vVelocity);
			self->Physics.groundEntNum = groundEntNum;
			self->Physics.bHasGroundPlane = bHasGroundPlane;
			self->Physics.groundplaneSlope = groundplaneSlope;
			self->Physics.iFootstepTimer = iFootstepTimer;
			VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

			if ( !Actor_Physics(&self->Physics) )
			{
				self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
				return qfalse;
			}

			if ( distanceSqrd < Vec2DistanceSq(self->Physics.vOrigin, other->r.currentOrigin)
				&& Vec2DistanceSq(self->Physics.vOrigin, self->ent->r.currentOrigin) > lengthSqrd * (Square(0.75f) * Square(0.75f) * 0.25f)
				&& Actor_MoveAwayNoWorse(self) )
			{
				self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
				self->ent->flags |= newFlags;
				return qtrue;
			}
		}
	}

	self->Physics.iHitEntnum = other->s.number;

	if ( other->actor && !other->actor->pCloseEnt )
	{
		other->actor->pCloseEnt = self->ent;
	}

	self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);

	VectorClear(self->Physics.vVelocity);
	self->Physics.groundEntNum = groundEntNum;
	self->Physics.bHasGroundPlane = bHasGroundPlane;
	self->Physics.groundplaneSlope = groundplaneSlope;
	self->Physics.iFootstepTimer = iFootstepTimer;
	VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);

	return qtrue;
}

/*
==============
Actor_DoMove
==============
*/
void Actor_DoMove( actor_t *self )
{
	unsigned short oldGroundEntNum;
	qboolean bSuccess;
	pathnode_t *node;
	float deltaHeight;
	int iNodeCount;
	float bestDist;
	int i;
	pathnode_t *pTestNode;
	float dist;
	vec3_t vOrigin;
	pathsort_t nodes[64];
	vec3_t forward;
	vec3_t right;
	vec3_t vWishDelta;

	oldGroundEntNum = self->Physics.groundEntNum;

	switch ( self->Physics.ePhysicsType )
	{
	case AIPHYS_NORMAL_ABSOLUTE:
		break;
	default:
		YawVectors(self->fDesiredBodyYaw, forward, right);
		VectorCopy(self->Physics.vWishDelta, vWishDelta);
		VectorScale(forward, vWishDelta[0], self->Physics.vWishDelta);
		VectorMA(self->Physics.vWishDelta, -vWishDelta[1], right, self->Physics.vWishDelta);
		self->Physics.vWishDelta[2] += vWishDelta[2];
		break;
	}

	self->Physics.fGravity = g_gravity->current.decimal;

	if ( self->eAnimMode == AI_ANIM_MOVE_CODE && self->moveMode && Actor_HasPath(self) && !self->pCloseEnt )
	{
		goto followPath;
	}

	if ( (self->eAnimMode == AI_ANIM_MOVE_CODE || self->eAnimMode == AI_ANIM_USE_BOTH_DELTAS_ZONLY_PHYSICS) && self->pCloseEnt )
	{
		bSuccess = Actor_PhysicsMoveAway(self);

		if ( !bSuccess && Actor_HasPath(self) )
		{
			goto followPath;
		}
	}
	else
	{
		self->ent->flags &= ~(FL_DODGE_LEFT | FL_DODGE_RIGHT);
		VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);
		bSuccess = Actor_Physics(&self->Physics);
	}

	if ( !bSuccess )
	{
		VectorCopy(self->ent->r.currentOrigin, vOrigin);
		iNodeCount = Path_NodesInCylinder(self->ent->r.currentOrigin, 384.0f, 128.0f, nodes, ARRAY_COUNT(nodes), -1);

		node = NULL;
		bestDist = FLT_MAX;

		for ( i = 0; i < iNodeCount; i++ )
		{
			pTestNode = nodes[i].node;
			dist = Vec3DistanceSq(vOrigin, pTestNode->constant.vOrigin);

			if ( bestDist < dist )
			{
				continue;
			}

			bestDist = dist;
			node = pTestNode;
		}

		if ( node )
		{
			deltaHeight = node->constant.vOrigin[2] - self->ent->r.currentOrigin[2];

			if ( deltaHeight > 8.0f )
			{
				deltaHeight = 8.0f;
			}
			else if ( deltaHeight < 0.0f )
			{
				deltaHeight = deltaHeight < -18.0f ? -8.0f : 0.0f;
			}

			VectorCopy(self->ent->r.currentOrigin, self->Physics.vOrigin);
			self->Physics.vOrigin[2] += deltaHeight;
			self->Physics.vVelocity[2] = 0.0f;
		}
	}

	goto done;

followPath:
	bSuccess = Actor_PhysicsAndDodge(self);

	if ( bSuccess )
	{
		if ( self->Path.lookaheadDir[2] > 4.0f && self->Physics.vWishDelta[2] > 0.0f
			&& self->Physics.vOrigin[2] <= self->ent->r.currentOrigin[2] )
		{
			bSuccess = qfalse;
		}
		else if ( self->sentient->bNearestNodeBad )
		{
			Sentient_InvalidateNearestNode(self->sentient);
			Sentient_NearestNode(self->sentient);

			if ( self->sentient->bNearestNodeBad )
			{
				bSuccess = qfalse;
			}
		}
	}

	if ( !bSuccess )
	{
		VectorAdd(self->ent->r.currentOrigin, self->Physics.vWishDelta, self->Physics.vOrigin);
		self->Physics.vVelocity[2] = 0.0f;
		self->Path.wDodgeEntity = ENTITYNUM_NONE;

		if ( self->Path.fLookaheadAmount < 64.0f )
		{
			self->Path.fLookaheadAmount = 64.0f;
		}
	}

done:
	VectorCopy(self->Physics.vOrigin, self->ent->r.currentOrigin);
	self->Physics.ePhysicsType = AIPHYS_BAD;
	self->ent->s.groundEntityNum = self->Physics.groundEntNum;

	if ( oldGroundEntNum != self->Physics.groundEntNum )
	{
		Scr_Notify(self->ent, scr_const.groundEntChanged, 0);
	}
}

/*
==============
Actor_UpdateProneInformation
==============
*/
void Actor_UpdateProneInformation( actor_t *self, qboolean bDoProneCheck )
{
	float fDiff;
	float fLow;
	float fHigh;
	float fLevel;
	XAnimTree_s *pAnimTree;

	if ( bDoProneCheck )
	{
		self->bProneOK = BG_CheckProneValid(self->ent->s.number, self->ent->r.currentOrigin, actorMaxs[0], 48.0f,
			self->ent->r.currentAngles[YAW], &self->ProneInfo.fTorsoHeight, &self->ProneInfo.fTorsoPitch,
			&self->ProneInfo.fWaistPitch, qtrue, qtrue, NULL, ENT_HANDLER_ACTOR_INIT, PCT_ACTOR, 66.0f);
	}
	else
	{
		self->fProneLastDiff = 360.0f;
	}

	fDiff = AngleSubtract(self->ProneInfo.fWaistPitch, self->ProneInfo.fTorsoPitch);

	if ( self->fProneLastDiff != fDiff )
	{
		pAnimTree = G_GetActorAnimTree(self);

		fLow = 0.0f;
		fHigh = 0.0f;

		if ( fDiff < 0.0f )
		{
			fLow = fDiff * self->fInvProneAnimLowPitch;
			if ( fLow > 0.99f )
			{
				fLow = 0.99f;
			}
			fLevel = 1.0f - fLow;
		}
		else
		{
			fHigh = fDiff * self->fInvProneAnimHighPitch;
			if ( fHigh > 0.99f )
			{
				fHigh = 0.99f;
			}
			fLevel = 1.0f - fHigh;
		}

		XAnimSetGoalWeight(pAnimTree, self->animProneLow, fLow, 0.05f, 1.0f, 0, 0, 0);
		XAnimSetGoalWeight(pAnimTree, self->animProneLevel, fLevel, 0.05f, 1.0f, 0, 0, 0);
		XAnimSetGoalWeight(pAnimTree, self->animProneHigh, fHigh, 0.05f, 1.0f, 0, 0, 0);
		self->fProneLastDiff = fDiff;
	}
}


/*
==============
actor_controller
==============
*/
void actor_controller( const gentity_t *self, int *partBits )
{
	actor_prone_info_t *pProneInfo;
	DObjAnimMat *rotTrans;
	int boneIndex;
	float fFrac;

	pProneInfo = &self->actor->ProneInfo;

	if ( !BG_ActorIsProne(pProneInfo, level.time) )
	{
		return;
	}

	boneIndex = SV_DObjGetBoneIndex(self, scr_const.tag_origin);

	if ( boneIndex < 0 )
	{
		Com_Printf("actor (entnum %d) does not have a tag_origin\n", self->s.number);
		return;
	}

	if ( !SV_DObjSetRotTransIndex(self, partBits, boneIndex) )
	{
		return;
	}

	fFrac = BG_GetActorProneFraction(pProneInfo, level.time);

	rotTrans = &SV_DObjGetRotTransArray((gentity_t *)self)[boneIndex];
	PitchToQuat(fFrac * pProneInfo->fTorsoPitch, rotTrans->quat);
	rotTrans->transWeight = 0.0f;
	rotTrans->trans[0] = 0.0f;
	rotTrans->trans[1] = 0.0f;
	rotTrans->trans[2] = fFrac * pProneInfo->fTorsoHeight;
}

/*
==============
Actor_PointNear
==============
*/
bool Actor_PointNear( const float *vPoint, const float *vGoalPos )
{
	if ( Square(vPoint[2] - vGoalPos[2]) > Square(80.0f) )
	{
		return false;
	}

	return Vec2DistanceSq(vPoint, vGoalPos) <= Square(AT_GOAL_DIST);
}

/*
==============
Actor_PointNearNode
==============
*/
bool Actor_PointNearNode( const float *vPoint, const pathnode_t *node )
{
	if ( Square(vPoint[2] - node->constant.vOrigin[2]) > Square(80.0f) )
	{
		return false;
	}

	return Vec2DistanceSq(vPoint, node->constant.vOrigin) <= Square(AT_GOAL_DIST);
}

/*
==============
Actor_PointAtGoal
==============
*/
bool Actor_PointAtGoal( const float *vPoint, const actor_goal_t *goal )
{
	gentity_t *volume;

	if ( Square(vPoint[2] - goal->pos[2]) > Square(goal->height) )
	{
		return false;
	}

	if ( Vec2DistanceSq(vPoint, goal->pos) > Square(goal->radius) )
	{
		return false;
	}

	volume = goal->volume;

	if ( volume && !SV_EntityContact(vPoint, vPoint, volume) )
	{
		return false;
	}

	return true;
}

/*
==============
Actor_PointNearGoal
==============
*/
bool __fastcall Actor_PointNearGoal( const float *vPoint, const actor_goal_t *goal, float buffer )
{
	if ( Square(vPoint[2] - goal->pos[2]) > Square(goal->height) )
	{
		return false;
	}

	buffer += goal->radius;
	buffer *= buffer;

	if ( Vec2DistanceSq(vPoint, goal->pos) > buffer )
	{
		return false;
	}

	return true;
}

/*
==============
Actor_PointAt
==============
*/
bool Actor_PointAt( const float *vPoint, const float *vGoalPos )
{
	if ( Square(vPoint[2] - vGoalPos[2]) > Square(80.0f) )
	{
		return false;
	}

	return Vec2DistanceSq(vPoint, vGoalPos) <= Square(2.0f);
}

/*
==============
Actor_IsAtGoal
==============
*/
bool Actor_IsAtGoal( actor_t *self )
{
	gentity_t *ent;

	ent = self->ent;
	if ( !Actor_PointAtGoal(ent->r.currentOrigin, &self->codeGoal) )
	{
		return false;
	}

	if ( !Actor_HasPath(self) )
	{
		if ( !self->sentient->pClaimedNode )
		{
			return true;
		}

		return Actor_IsNearClaimedNode(self);
	}

	if ( !Actor_PointAtGoal(self->Path.vFinalGoal, &self->codeGoal) )
	{
		return false;
	}

	if ( !self->sentient->pClaimedNode || Actor_KeepClaimedNode(self) )
	{
		return true;
	}

	return Actor_PointAt(ent->r.currentOrigin, self->sentient->pClaimedNode->constant.vOrigin);
}

/*
==============
Actor_IsAtScriptGoal
==============
*/
bool Actor_IsAtScriptGoal( actor_t *self )
{
	if ( !Actor_PointAtGoal(self->ent->r.currentOrigin, &self->scriptGoal) )
	{
		return false;
	}

	if ( !Actor_HasPath(self) )
	{
		return true;
	}

	return Actor_PointAtGoal(self->Path.vFinalGoal, &self->scriptGoal);
}

/*
==============
Actor_IsNearClaimedNode
==============
*/
bool Actor_IsNearClaimedNode( actor_t *self )
{
	if ( Actor_KeepClaimedNode(self) )
	{
		return true;
	}

	return Actor_PointNearNode(self->ent->r.currentOrigin, self->sentient->pClaimedNode);
}

/*
==============
Actor_FindPathToGoalDirectInternal
==============
*/
static bool __fastcall Actor_FindPathToGoalDirectInternal( actor_t *self )
{
	vec3_t vNewGoalPos;
	pathnode_t *pNearestNode;
	int iPlaneCount;
	vec2_t vNormal[4];
	float dist[4];
	pathnode_t *pNodeTo;
	pathnode_t *pCloseNode;
	pathsort_t nodes[64];
	int nodeCount;
	team_t eTeam;
	vec3_t vGoalPos;
	float stepheight;
	float scale;

	if ( Actor_HasPath(self) )
	{
		if ( !Path_NeedsReevaluation(&self->Path) && Actor_PointAtGoal(self->Path.vFinalGoal, &self->codeGoal) )
		{
			return true;
		}

		Actor_ClearPath(self);
	}
	else if ( Actor_PointAtGoal(self->ent->r.currentOrigin, &self->codeGoal) )
	{
		return true;
	}

	scale = fabs(self->sideMove);
	if ( scale > self->codeGoal.radius - 15.0f )
	{
		scale = self->codeGoal.radius - 15.0f;
	}

	if ( scale <= 0.0f )
	{
		return Actor_FindPath(self, self->codeGoal.pos, qtrue);
	}

	iPlaneCount = Actor_GetSuppressionPlanes(self, vNormal, dist);
	Sentient_InvalidateNearestNode(self->sentient);

	if ( iPlaneCount )
	{
		pNearestNode = Sentient_NearestNodeSuppressed(self->sentient, vNormal, dist, iPlaneCount);

		if ( !pNearestNode )
		{
			return false;
		}

		pNodeTo = Path_NearestNodeNotCrossPlanes(self->codeGoal.pos, nodes, -2, 192.0f, vNormal, dist, iPlaneCount,
			&nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK);
	}
	else
	{
		pNearestNode = Sentient_NearestNode(self->sentient);

		if ( !pNearestNode )
		{
			return false;
		}

		pNodeTo = Path_NearestNode(self->codeGoal.pos, nodes, -2, 192.0f, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK);
	}

	if ( !pNodeTo )
	{
		return false;
	}

	vec2_t vSideDir;
	float *goalPos;
	Vector2Set(vSideDir, self->Path.lookaheadDir[1], -self->Path.lookaheadDir[0]);

	if ( self->sideMove < 0.0f )
	{
		scale = -scale;
	}

	goalPos = self->codeGoal.pos;
	vNewGoalPos[0] = goalPos[0] + vSideDir[0] * scale;
	vNewGoalPos[1] = goalPos[1] + vSideDir[1] * scale;
	vNewGoalPos[2] = self->codeGoal.pos[2];

	eTeam = self->sentient->eTeam;
	stepheight = self->Physics.prone ? 10.0f : 18.0f;

	pCloseNode = Path_FindCloseNode(eTeam, pNodeTo, vNewGoalPos, qtrue);
	Path_PredictionTrace(pCloseNode->constant.vOrigin, vNewGoalPos, ENTITYNUM_NONE, MASK_ACTORSOLID & ~CONTENTS_BODY, vGoalPos, stepheight);

	if ( Actor_PointAtGoal(vGoalPos, &self->codeGoal) )
	{
		pNodeTo = pCloseNode;
	}
	else if ( Actor_PointAtGoal(pCloseNode->constant.vOrigin, &self->codeGoal) )
	{
		pNodeTo = pCloseNode;
		VectorCopy(pCloseNode->constant.vOrigin, vGoalPos);
	}
	else
	{
		VectorCopy(self->codeGoal.pos, vGoalPos);
	}

	if ( iPlaneCount )
	{
		Path_FindPathFromToNotCrossPlanes(&self->Path, eTeam, pNearestNode, self->ent->r.currentOrigin, pNodeTo, vGoalPos,
			vNormal, dist, iPlaneCount, qtrue);
	}
	else
	{
		Path_FindPathFromTo(&self->Path, eTeam, pNearestNode, self->ent->r.currentOrigin, pNodeTo, vGoalPos, qtrue);
	}

	return Actor_HasPath(self);
}

/*
==============
Actor_HandleInvalidPath
==============
*/
static void Actor_HandleInvalidPath( actor_t *self )
{
	self->iTeamMoveWaitTime = level.time + 500;

	if ( ai_badPathSpam->current.boolean )
	{
		Com_Printf("AI (entity %d, origin %.1f %.1f %.1f) couldn't find path to goal.\n", self->ent->s.number,
			self->ent->r.currentOrigin[0], self->ent->r.currentOrigin[1], self->ent->r.currentOrigin[2]);
	}
}

/*
==============
Actor_FindPathToGoalDirect
==============
*/
static void Actor_FindPathToGoalDirect( actor_t *self )
{
	bool bResult;

	bResult = Actor_FindPathToGoalDirectInternal(self);

	if ( !Actor_HasPath(self) )
	{
		Actor_ClearPileUp(self);

		if ( !bResult )
		{
			Actor_HandleInvalidPath(self);
		}
	}
}

/*
==============
Actor_FindPathToClaimNode
==============
*/
static bool Actor_FindPathToClaimNode( actor_t *self, pathnode_t *node )
{
	bool bHadPath;
	bool validPath;

	bHadPath = Actor_HasPath(self);
	validPath = Actor_FindPath(self, node->constant.vOrigin, qtrue);

	if ( !Actor_HasPath(self) )
	{
		Actor_ClearPileUp(self);

		if ( !validPath )
		{
			Actor_HandleInvalidPath(self);
		}

		return validPath;
	}

	if ( !bHadPath
	     && !( ( 1 << node->constant.type ) & ( ( 1 << NODE_COVER_RIGHT ) | ( 1 << NODE_COVER_LEFT ) | ( 1 << NODE_COVER_WIDE_RIGHT ) | ( 1 << NODE_COVER_WIDE_LEFT ) ) )
	     && Actor_PointNearNode(self->ent->r.currentOrigin, node)
	     && Actor_PointAtGoal(self->ent->r.currentOrigin, &self->codeGoal) )
	{
		Actor_ClearPath(self);
		Actor_ClearPileUp(self);
	}

	return true;
}

/*
==============
Actor_FindClaimedNode
==============
*/
static pathnode_t *Actor_FindClaimedNode( actor_t *self )
{
	bool atGoal;
	pathnode_t *pClaimedNode;
	pathnode_t *node;

	pClaimedNode = self->sentient->pClaimedNode;

	if ( pClaimedNode )
	{
		atGoal = Actor_PointAtGoal(pClaimedNode->constant.vOrigin, &self->codeGoal);

		if ( atGoal && Actor_Cover_IsValidCover(self, pClaimedNode) )
		{
			return pClaimedNode;
		}
	}
	else
	{
		atGoal = false;
	}

	node = Actor_Cover_FindBestCover(self, NULL, NULL, NULL);

	if ( node )
	{
		return node;
	}

	if ( atGoal )
	{
		return self->sentient->pClaimedNode;
	}

	return NULL;
}

/*
==============
Actor_IsCloseToSegment
==============
*/
static bool Actor_IsCloseToSegment( const float *origin, const float *pathPoint, float len, const float *dir, float requiredDistFromPathSq )
{
	vec2_t vDelta;
	float dot;
	float newDistFromPathSq;

	Vector2Subtract(pathPoint, origin, vDelta);
	dot = Dot2Product(vDelta, dir);

	if ( dot >= len )
	{
		return false;
	}

	if ( dot <= 0.0f )
	{
		newDistFromPathSq = Dot2Product(vDelta, vDelta);
	}
	else
	{
		newDistFromPathSq = Square(vDelta[0] * dir[1] - vDelta[1] * dir[0]);
	}

	return newDistFromPathSq < requiredDistFromPathSq;
}

/*
==============
Actor_IsAlongPath
==============
*/
static bool Actor_IsAlongPath( actor_t *self, const float *origin, const float *pathPoint, qboolean hadPath )
{
	int i;
	float pathDist;
	float pathEnemyFightDist;
	float pathEnemyLookahead;
	float pathEnemyLookaheadSq;
	float len;
	path_t *path;

	pathEnemyLookahead = self->pathEnemyLookahead;

	if ( !hadPath )
	{
		pathEnemyLookahead += 256.0f;
	}

	pathEnemyLookaheadSq = Square(pathEnemyLookahead);

	if ( Vec2DistanceSq(self->ent->r.currentOrigin, origin) < pathEnemyLookaheadSq )
	{
		return true;
	}

	if ( Actor_IsCloseToSegment(origin, pathPoint, self->Path.fLookaheadDist, self->Path.lookaheadDir, pathEnemyLookaheadSq) )
	{
		return true;
	}

	path = &self->Path;
	i = path->lookaheadNextNode;

	if ( Actor_IsCloseToSegment(origin, path->pts[i].vOrigPoint, path->fLookaheadDistToNextNode, path->pts[i].fDir2D, pathEnemyLookaheadSq) )
	{
		return true;
	}

	pathDist = path->fLookaheadDist + path->fLookaheadDistToNextNode;
	pathEnemyFightDist = self->pathEnemyFightDist;

	for ( ;; )
	{
		if ( pathDist >= pathEnemyFightDist )
		{
			return false;
		}

		i--;

		if ( i < 0 )
		{
			return false;
		}

		len = path->pts[i].fOrigLength;

		if ( Actor_IsCloseToSegment(origin, path->pts[i].vOrigPoint, len, path->pts[i].fDir2D, pathEnemyLookaheadSq) )
		{
			return true;
		}

		pathDist += len;
	}
}

/*
==============
Actor_CanSeeEnemyViaClaimedNode
==============
*/
bool Actor_CanSeeEnemyViaClaimedNode( actor_t *self )
{
	pathnode_t *pClaimedNode;
	pathnode_t *pEnemyNode;

	pClaimedNode = self->sentient->pClaimedNode;

	if ( !pClaimedNode )
	{
		return false;
	}

	pEnemyNode = Sentient_NearestNode(Actor_GetTargetSentient(self));

	return pEnemyNode && Path_ExpandedNodeVisible(pClaimedNode, pEnemyNode);
}

/*
==============
Actor_CanSeeEnemyExtended
==============
*/
bool Actor_CanSeeEnemyExtended( actor_t *self, qboolean useClaimedNode )
{
	sentient_t *enemy;
	int iLastVisTime;

	enemy = Actor_GetTargetSentient(self);

	if ( useClaimedNode )
	{
		pathnode_t *pClaimedNode = self->sentient->pClaimedNode;
		if ( pClaimedNode )
		{
			pathnode_t *pEnemyNode = Sentient_NearestNode(enemy);
			if ( pEnemyNode && Path_ExpandedNodeVisible(pClaimedNode, pEnemyNode) )
			{
				return true;
			}
		}
	}

	sentient_info_t *pInfo = &self->sentientInfo[enemy - level.sentients];
	return pInfo->VisCache.iLastVisTime && level.time - pInfo->VisCache.iLastVisTime < 5000;
}

/*
==============
Actor_KnowAboutEnemy
==============
*/
bool __fastcall Actor_KnowAboutEnemy( actor_t *self, qboolean hadPath )
{
	sentient_t *enemy;
	sentient_info_t *pInfo;

	enemy = Actor_GetTargetSentient(self);

	if ( !enemy )
	{
		return false;
	}

	if ( !hadPath && Actor_CanSeeEnemyViaClaimedNode(self) )
	{
		return true;
	}

	pInfo = &self->sentientInfo[enemy - level.sentients];

	return pInfo->lastKnownPosTime && level.time - pInfo->lastKnownPosTime < 5000;
}

/*
==============
Actor_TryUseEnemyGoal
==============
*/
bool Actor_TryUseEnemyGoal( actor_t *self )
{
	sentient_t *enemy;

	enemy = Actor_GetTargetSentient(self);

	if ( !enemy )
	{
		return false;
	}

	if ( self->useEnemyGoal )
	{
		return false;
	}

	if ( Vec2DistanceSq(enemy->ent->r.currentOrigin, self->ent->r.currentOrigin) >= Square(self->pathEnemyFightDist) )
	{
		return false;
	}

	if ( !Actor_KnowAboutEnemy(self, qtrue) )
	{
		return false;
	}

	if ( !Actor_CanSeeEnemyExtended(self, qtrue) )
	{
		return false;
	}

	self->useEnemyGoal = true;
	Actor_UpdateGoalPos(self);
	return true;
}

/*
==============
Actor_CheckStop
==============
*/
static bool Actor_CheckStop( actor_t *self, bool canUseEnemyGoal, pathnode_t *node, qboolean hadPath )
{
	sentient_t *enemy;
	vec2_t vPoint;
	vec2_t vDelta;
	path_t *pPath;
	float fDist;

	enemy = Actor_GetTargetSentient(self);

	if ( !enemy )
	{
		return false;
	}

	if ( !Actor_HasPath(self) )
	{
		return false;
	}

	if ( Vec2DistanceSq(enemy->ent->r.currentOrigin, self->ent->r.currentOrigin) >= Square(self->pathEnemyFightDist) )
	{
		return false;
	}

	if ( node && Actor_PointNearNode(self->ent->r.currentOrigin, node) )
	{
		return false;
	}

	if ( !Actor_CanSeeEnemyExtended(self, !hadPath) )
	{
		return false;
	}

	pPath = &self->Path;
	VectorMA2(self->ent->r.currentOrigin, pPath->fLookaheadDist, pPath->lookaheadDir, vPoint);
	Vector2Subtract(vPoint, enemy->ent->r.currentOrigin, vDelta);

	if ( Dot2Product(vDelta, pPath->lookaheadDir) > 0.0f && Dot2Product(vDelta, vDelta) < Square(pPath->fLookaheadDist) )
	{
		if ( canUseEnemyGoal && !self->useEnemyGoal )
		{
			self->useEnemyGoal = true;
			Actor_UpdateGoalPos(self);
		}

		return true;
	}

	if ( Actor_PointAtGoal(self->ent->r.currentOrigin, &self->codeGoal) && Actor_CanSeeEnemy(self) )
	{
		if ( !node )
		{
			return true;
		}

		fDist = Vec2Distance(enemy->ent->r.currentOrigin, node->constant.vOrigin);

		if ( Path_DistanceGreaterThan(pPath, fDist) )
		{
			return true;
		}
	}

	if ( !canUseEnemyGoal )
	{
		return false;
	}

	if ( self->useEnemyGoal )
	{
		return false;
	}

	if ( Actor_PointAtGoal(self->ent->r.currentOrigin, &self->codeGoal) )
	{
		return false;
	}

	if ( !Actor_IsAlongPath(self, enemy->ent->r.currentOrigin, vPoint, hadPath) )
	{
		return false;
	}

	self->useEnemyGoal = true;
	Actor_UpdateGoalPos(self);

	if ( self->sentient->pClaimedNode && Actor_PointAtGoal(self->sentient->pClaimedNode->constant.vOrigin, &self->codeGoal) )
	{
		return node != self->sentient->pClaimedNode;
	}

	return !node || !Actor_PointAtGoal(node->constant.vOrigin, &self->codeGoal);
}

/*
==============
Actor_FindPathToGoal
==============
*/
void Actor_FindPathToGoal( actor_t *self )
{
	sentient_t *sentient;
	pathnode_t *node;
	qboolean hadPath;
	bool canUseEnemyGoal;

	if ( self->ent->tagInfo )
	{
		Actor_ClearPath(self);
		return;
	}

	hadPath = Actor_HasPath(self);

	if ( !hadPath && level.time < self->iTeamMoveWaitTime )
	{
		return;
	}

	if ( Actor_KeepClaimedNode(self) )
	{
		Actor_ClearPath(self);
		self->iTeamMoveWaitTime = level.time + 500;
		return;
	}

	Actor_UpdateDesiredChainPos(self);
	canUseEnemyGoal = Actor_KnowAboutEnemy(self, hadPath);

	if ( !canUseEnemyGoal )
	{
		self->useEnemyGoal = false;
	}

	Actor_UpdateGoalPos(self);
	node = Actor_FindClaimedNode(self);
	sentient = self->sentient;

	if ( node )
	{
		if ( !Actor_FindPathToClaimNode(self, node) )
		{
			Path_MarkNodeInvalid(node, sentient->eTeam);
			self->iTeamMoveWaitTime = level.time + 500;
			node = NULL;
		}
		else if ( !Actor_HasPath(self) && self->useEnemyGoal )
		{
			self->useEnemyGoal = false;
			self->iTeamMoveWaitTime = level.time + 500;
		}
	}
	else if ( !self->useEnemyGoal )
	{
		Actor_FindPathToGoalDirect(self);
	}
	else
	{
		self->useEnemyGoal = false;
		Actor_ClearPath(self);
		self->iTeamMoveWaitTime = level.time + 500;
	}

	if ( Actor_CheckStop(self, canUseEnemyGoal, node, hadPath) )
	{
		Actor_ClearPath(self);
		self->iTeamMoveWaitTime = level.time + 500;
		return;
	}

	if ( node )
	{
		Sentient_ClaimNode(sentient, node);
	}
}

/*
==============
Actor_FindPath
==============
*/
bool __fastcall Actor_FindPath( actor_t *self, float *vGoalPos, qboolean bAllowNegotiationLinks )
{
	pathnode_t *pNearestNode;
	int iPlaneCount;
	vec2_t vNormal[4];
	float dist[4];

	if ( self->ent->tagInfo )
	{
		Actor_ClearPath(self);
		return true;
	}

	if ( Actor_HasPath(self) )
	{
		if ( !Path_NeedsReevaluation(&self->Path) && Actor_PointAt(self->Path.vFinalGoal, vGoalPos) )
		{
			return true;
		}

		Actor_ClearPath(self);
	}
	else if ( Actor_PointAt(self->ent->r.currentOrigin, vGoalPos) )
	{
		return true;
	}

	iPlaneCount = Actor_GetSuppressionPlanes(self, vNormal, dist);
	Sentient_InvalidateNearestNode(self->sentient);

	if ( iPlaneCount )
	{
		pNearestNode = Sentient_NearestNodeSuppressed(self->sentient, vNormal, dist, iPlaneCount);

		if ( !pNearestNode )
		{
			return false;
		}

		Path_FindPathFromNotCrossPlanes(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, vGoalPos,
			vNormal, dist, iPlaneCount, bAllowNegotiationLinks);
	}
	else
	{
		pNearestNode = Sentient_NearestNode(self->sentient);

		if ( !pNearestNode )
		{
			return false;
		}

		Path_FindPathFrom(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, vGoalPos, bAllowNegotiationLinks);
	}

	return Actor_HasPath(self);
}

/*
==============
Actor_RecalcPath
==============
*/
void __fastcall Actor_RecalcPath( actor_t *self )
{
	qboolean bAllowNegotiationLinks;
	pathnode_t *pNearestNode;

	if ( !Actor_HasPath(self) )
	{
		return;
	}

	bAllowNegotiationLinks = Path_AllowsObstacleNegotiation(&self->Path);
	Actor_ClearPath(self);
	self->Path.flags |= 0x80;
	Sentient_InvalidateNearestNode(self->sentient);
	pNearestNode = Sentient_NearestNode(self->sentient);

	if ( !pNearestNode )
	{
		return;
	}

	Path_FindPathFrom(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, self->Path.vFinalGoal, bAllowNegotiationLinks);
	self->Path.flags |= 0x80;
}

/*
==============
Actor_FindPathToNode
==============
*/
bool __fastcall Actor_FindPathToNode( actor_t *self, pathnode_t *pGoalNode, qboolean bSuppressable )
{
	pathnode_t *pNearestNode;
	int iPlaneCount;
	vec2_t vNormal[4];
	float dist[4];
	pathsort_t nodes[64];
	int nodeCount;

	if ( Actor_HasPath(self) )
	{
		if ( !Path_NeedsReevaluation(&self->Path) && Actor_PointAt(self->Path.vFinalGoal, pGoalNode->constant.vOrigin) )
		{
			return true;
		}

		Actor_ClearPath(self);
	}
	else if ( Actor_PointAt(self->ent->r.currentOrigin, pGoalNode->constant.vOrigin) )
	{
		return true;
	}

	Sentient_InvalidateNearestNode(self->sentient);

	if ( bSuppressable )
	{
		iPlaneCount = Actor_GetSuppressionPlanes(self, vNormal, dist);
		pNearestNode = Sentient_NearestNodeSuppressed(self->sentient, vNormal, dist, iPlaneCount);
	}
	else
	{
		iPlaneCount = 0;
		pNearestNode = Sentient_NearestNode(self->sentient);
	}

	if ( !pNearestNode )
	{
		return false;
	}

	if ( pGoalNode->constant.spawnflags & PNF_DONTLINK )
	{
		pGoalNode = Path_NearestNode(pGoalNode->constant.vOrigin, nodes, -2, 192.0f, &nodeCount, NEAREST_NODE_DO_HEIGHT_CHECK);

		if ( !pGoalNode )
		{
			return false;
		}
	}

	if ( iPlaneCount )
	{
		Path_FindPathFromToNotCrossPlanes(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, pGoalNode,
			pGoalNode->constant.vOrigin, vNormal, dist, iPlaneCount, qtrue);
	}
	else
	{
		Path_FindPathFromTo(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, pGoalNode,
			pGoalNode->constant.vOrigin, qtrue);
	}

	return Actor_HasPath(self);
}

/*
==============
Actor_FindPathToSentient
==============
*/
bool __fastcall Actor_FindPathToSentient( actor_t *self, sentient_t *pGoalEnt, qboolean bSuppressable )
{
	pathnode_t *pNearestNode;
	pathnode_t *pGoalNode;
	vec3_t vGoalPos;
	int iPlaneCount;
	vec2_t vNormal[4];
	float dist[4];

	Sentient_GetOrigin(pGoalEnt, vGoalPos);

	if ( Actor_HasPath(self) )
	{
		if ( !Path_NeedsReevaluation(&self->Path) && Actor_PointAt(self->Path.vFinalGoal, vGoalPos) )
		{
			return true;
		}

		Actor_ClearPath(self);
	}

	Sentient_InvalidateNearestNode(self->sentient);

	if ( bSuppressable )
	{
		iPlaneCount = Actor_GetSuppressionPlanes(self, vNormal, dist);
		pNearestNode = Sentient_NearestNodeSuppressed(self->sentient, vNormal, dist, iPlaneCount);

		if ( !pNearestNode )
		{
			return false;
		}

		pGoalNode = Sentient_NearestNodeSuppressed(pGoalEnt, vNormal, dist, iPlaneCount);

		if ( !pGoalNode )
		{
			return false;
		}

		Path_FindPathFromToNotCrossPlanes(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, pGoalNode,
			vGoalPos, vNormal, dist, iPlaneCount, qtrue);
	}
	else
	{
		pNearestNode = Sentient_NearestNode(self->sentient);

		if ( !pNearestNode )
		{
			return false;
		}

		pGoalNode = Sentient_NearestNode(pGoalEnt);

		if ( !pGoalNode )
		{
			return false;
		}

		Path_FindPathFromTo(&self->Path, self->sentient->eTeam, pNearestNode, self->ent->r.currentOrigin, pGoalNode, vGoalPos, qtrue);
	}

	return Actor_HasPath(self);
}

/*
==============
Actor_FindPathInGoalNear
==============
*/
void __fastcall Actor_FindPathInGoalNear( actor_t *self, const float *vGoalPos, float fWithinDistSqrd )
{
	int iPlaneCount;
	vec2_t vNormal[4];
	float dist[4];

	Actor_ClearPath(self);
	iPlaneCount = Actor_GetSuppressionPlanes(self, vNormal, dist);

	if ( iPlaneCount )
	{
		Path_FindPathInCylinderNearNotCrossPlanes(&self->Path, self->sentient->eTeam, self->ent->r.currentOrigin, vGoalPos,
			&self->codeGoal, fWithinDistSqrd, vNormal, dist, iPlaneCount, qtrue);
	}
	else
	{
		Path_FindPathInCylinderNear(&self->Path, self->sentient->eTeam, self->ent->r.currentOrigin, vGoalPos,
			&self->codeGoal, fWithinDistSqrd, qtrue);
	}
}

/*
==============
Actor_FindPathAway
==============
*/
void __fastcall Actor_FindPathAway( actor_t *self, const float *vBadPos, float fMinSafeDist, qboolean bSuppressable, qboolean bAllowNegotiationLinks )
{
	int iPlaneCount;
	vec2_t vNormal[4];
	float dist[4];

	Actor_ClearPath(self);

	if ( bSuppressable )
	{
		iPlaneCount = Actor_GetSuppressionPlanes(self, vNormal, dist);

		if ( iPlaneCount )
		{
			Path_FindPathAwayNotCrossPlanes(&self->Path, self->sentient->eTeam, self->ent->r.currentOrigin, vBadPos, fMinSafeDist,
				vNormal, dist, iPlaneCount, bAllowNegotiationLinks);
			return;
		}
	}

	Path_FindPathAway(&self->Path, self->sentient->eTeam, self->ent->r.currentOrigin, vBadPos, fMinSafeDist, bAllowNegotiationLinks);
}

/*
==============
Actor_BadPlacesChanged
==============
*/
void Actor_BadPlacesChanged()
{
	actor_t *actor;

	for ( actor = Actor_FirstActor(-1); actor; actor = Actor_NextActor(actor, -1) )
	{
		if ( Actor_HasPath(actor) && Path_ContainsBadPlaceLink(&actor->Path, actor->sentient->eTeam) )
		{
			Actor_ClearPath(actor);
		}
	}
}

/*
==============
Actor_HasPath
==============
*/
bool __fastcall Actor_HasPath( actor_t *self )
{
	return Path_Exists(&self->Path);
}

/*
==============
Actor_InitPath
==============
*/
void Actor_InitPath( actor_t *self )
{
	Path_Begin(&self->Path);
	self->iTeamMoveDodgeTime = 0;
}

/*
==============
Actor_ClearPath
==============
*/
void __fastcall Actor_ClearPath( actor_t *self )
{
	Path_AddTrimmedAmount(&self->Path, self->ent->r.currentOrigin);
	Path_Clear(&self->Path);
	self->iTeamMoveDodgeTime = 0;
}

/*
==============
Actor_GetAnimDeltas
==============
*/
void Actor_GetAnimDeltas( actor_t *self, float *rotation, float *translation )
{
	XAnimCalcDelta(G_GetActorAnimTree(self), g_animRoot.index, rotation, translation, self->bUseGoalWeight);

	if ( ai_debugAnimDeltas->current.integer == self->ent->s.number )
	{
		Com_Printf("deltas = %g %g %g\n", translation[0], translation[1], translation[2]);
	}
}

/*
==============
Actor_PathEndActions
==============
*/
static void Actor_PathEndActions( actor_t *self )
{
	vec3_t vDelta;
	float fDistSqrd;
	float fScale;
	float fFrac;
	int iTimeLeft;

	if ( !self->Path.iPathEndTime )
	{
		if ( !self->Physics.bHasGroundPlane && self->Physics.groundEntNum == ENTITYNUM_NONE )
		{
			return;
		}

		if ( !Path_AttemptedCompleteLookahead(&self->Path) )
		{
			return;
		}

		if ( Path_UsesObstacleNegotiation(&self->Path) )
		{
			VectorSubtract(self->Path.pts[self->Path.wNegotiationStartNode].vOrigPoint, self->ent->r.currentOrigin, vDelta);

			if ( Dot2Product(vDelta, vDelta) <= Vec3LengthSq(self->Physics.vVelocity) * 0.005f + 0.000001f )
			{
				if ( Actor_PushState(self, AIS_NEGOTIATION) )
				{
					Path_GetObstacleNegotiationScript(&self->Path, &self->AnimScriptSpecific);
					VectorCopy(vDelta, self->Physics.vWishDelta);
				}
			}

			return;
		}
	}

	VectorSubtract(self->Path.pts[self->Path.wNegotiationStartNode].vOrigPoint, self->ent->r.currentOrigin, vDelta);

	if ( !self->Path.iPathEndTime )
	{
		fDistSqrd = Dot2Product(vDelta, vDelta);

		if ( fDistSqrd != 0.0f && !Path_CompleteLookahead(&self->Path) )
		{
			return;
		}

		float velSq = Vec2LengthSq(self->Physics.vVelocity);
		if ( velSq * 0.0625f < fDistSqrd )
		{
			return;
		}

		self->Path.iPathEndTime = level.time + 500;
	}

	iTimeLeft = self->Path.iPathEndTime - level.time;

	if ( iTimeLeft <= 0 )
	{
		Actor_ClearPath(self);
		VectorCopy(vDelta, self->Physics.vWishDelta);
		return;
	}

	if ( self->Physics.bHasGroundPlane )
	{
		fScale = 1.0f / self->Physics.groundplaneSlope;
	}
	else
	{
		fScale = 1.0f;
	}

	fFrac = 50.0f / iTimeLeft;
	fScale *= ( 2.0f - fFrac ) * fFrac;
	VectorScale(vDelta, fScale, self->Physics.vWishDelta);
}

/*
==============
Actor_UpdateAnglesAndDelta
==============
*/
void Actor_UpdateAnglesAndDelta( actor_t *self )
{
	gentity_t *ent;
	float yawChange;
	vec2_t rotation;
	vec3_t translation;

	ent = self->ent;

	switch ( self->eAnimMode )
	{
	case AI_ANIM_MOVE_CODE:
		if ( self->moveMode && Actor_HasPath(self) && !self->pCloseEnt )
		{
			Actor_GetAnimDeltas(self, rotation, translation);
			self->Physics.ePhysicsType = AIPHYS_NORMAL_ABSOLUTE;
			Path_UpdateMovementDelta(self, Vec2Length(translation));
			Actor_PathEndActions(self);
			yawChange = 0.0f;

			if ( ai_showPaths->current.integer )
			{
				Path_DebugDraw(&self->Path, ent->r.currentOrigin, qtrue);
			}
		}
		else
		{
			if ( Actor_HasPath(self) )
			{
				Path_UpdateLookahead(&self->Path, ent->r.currentOrigin, Actor_IsDodgeEntity(self, self->Physics.iHitEntnum), qfalse);
				Actor_AddStationaryMoveHistory(self);
			}

			self->Physics.ePhysicsType = AIPHYS_NORMAL_ABSOLUTE;
			VectorClear(self->Physics.vWishDelta);
			yawChange = 0.0f;

			if ( ai_showPaths->current.integer == 2 )
			{
				Path_DebugDraw(&self->Path, ent->r.currentOrigin, qtrue);
			}
		}
		break;

	case AI_ANIM_USE_POS_DELTAS:
		Actor_GetAnimDeltas(self, rotation, translation);
		self->Physics.ePhysicsType = AIPHYS_NORMAL_RELATIVE;
		Vector2Copy(translation, self->Physics.vWishDelta);
		self->Physics.vWishDelta[2] = 0.0f;
		yawChange = 0.0f;
		break;

	case AI_ANIM_USE_ANGLE_DELTAS:
		Actor_GetAnimDeltas(self, rotation, translation);
		self->Physics.ePhysicsType = AIPHYS_NORMAL_ABSOLUTE;
		VectorClear(self->Physics.vWishDelta);
		yawChange = RotationToYaw(rotation);
		break;

	case AI_ANIM_USE_BOTH_DELTAS:
		Actor_GetAnimDeltas(self, rotation, translation);
		self->Physics.ePhysicsType = AIPHYS_NORMAL_RELATIVE;
		Vector2Copy(translation, self->Physics.vWishDelta);
		self->Physics.vWishDelta[2] = 0.0f;
		yawChange = RotationToYaw(rotation);
		break;

	case AI_ANIM_USE_BOTH_DELTAS_NOCLIP:
		Actor_GetAnimDeltas(self, rotation, self->Physics.vWishDelta);
		self->Physics.ePhysicsType = AIPHYS_NOCLIP;
		yawChange = RotationToYaw(rotation);
		break;

	case AI_ANIM_USE_BOTH_DELTAS_NOGRAVITY:
		Actor_GetAnimDeltas(self, rotation, self->Physics.vWishDelta);
		self->Physics.ePhysicsType = AIPHYS_NOGRAVITY;
		yawChange = RotationToYaw(rotation);
		break;

	case AI_ANIM_USE_BOTH_DELTAS_ZONLY_PHYSICS:
		Actor_GetAnimDeltas(self, rotation, translation);
		self->Physics.ePhysicsType = AIPHYS_ZONLY_PHYSICS_RELATIVE;
		Vector2Copy(translation, self->Physics.vWishDelta);
		self->Physics.vWishDelta[2] = 0.0f;
		yawChange = RotationToYaw(rotation);
		break;

	default:
		yawChange = 0.0f;
		break;
	}

	if ( ai_debugAnimDeltas->current.integer == ent->s.number )
	{
		Com_Printf("yawChange = %g\n", yawChange);
	}

	if ( yawChange != 0.0f )
	{
		Actor_ChangeAngles(self, 0.0f, yawChange);
	}

	Actor_DecideOrientation(self);
	Actor_UpdateBodyAngle(self);
	Actor_UpdateLookAngles(self);
}

/*
==============
Actor_UpdateOriginAndAngles
==============
*/
void Actor_UpdateOriginAndAngles( actor_t *self )
{
	gentity_t *ent;

	ent = self->ent;

	if ( self->eAnimMode == AI_ANIM_NOPHYSICS )
	{
		return;
	}

	if ( ent->tagInfo )
	{
		G_SetFixedLink(ent, 1);
		Actor_ClearPath(self);
		Actor_UpdateAnglesAndDelta(self);
		VectorClear(self->Physics.vVelocity);
		VectorClear(self->Physics.vWishDelta);
		G_CalcTagAxis(ent, qtrue);
		return;
	}

	Actor_UpdateAnglesAndDelta(self);
	Actor_DoMove(self);

	if ( level.gentities[self->Physics.iHitEntnum].sentient )
	{
		self->iTeamMoveWaitTime = level.time + 500;
	}

	G_TouchEnts(ent, self->Physics.iNumTouch, self->Physics.iTouchEnts);
}

/*
==============
Actor_PredictOriginAndAngles
==============
*/
void Actor_PredictOriginAndAngles( actor_t *self )
{
	gentity_t *ent;

	ent = self->ent;
	Actor_UpdateAnglesAndDelta(self);
	Actor_DoMove(self);
	SV_DObjInitServerTime(ent, 0.05f);
}

/*
==============
Actor_PredictAnim
==============
*/
void Actor_PredictAnim( actor_t *self )
{
	gentity_t *ent;

	ent = self->ent;
	Scr_AddInt(G_DObjUpdateServerTime(ent, Scr_GetInt(0)));
}

/*
==============
Actor_AtClaimNode
==============
*/
qboolean Actor_AtClaimNode( actor_t *self )
{
	pathnode_t *node;

	node = self->sentient->pClaimedNode;

	if ( !node )
	{
		return qfalse;
	}

	return Actor_PointNearNode(self->ent->r.currentOrigin, node);
}

/*
==============
Actor_CheckCollisions
==============
*/
void Actor_CheckCollisions( actor_t *self )
{
	vec3_t vOrgSelf;
	actor_t *other;
	qboolean bStationary;
	int i;

	if ( self->pCloseEnt )
	{
		return;
	}

	VectorCopy(self->ent->r.currentOrigin, vOrgSelf);
	bStationary = self->pAnimScriptFunc == &g_scr_data.anim.grenade_cower || Actor_AtClaimNode(self);

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		other = &level.actors[i];

		if ( !other->inuse || other == self )
		{
			continue;
		}

		if ( bStationary && !level.gentities[other->Physics.iHitEntnum].sentient )
		{
			continue;
		}

		if ( Actor_PointNear(other->sentient->ent->r.currentOrigin, vOrgSelf) )
		{
			self->pCloseEnt = other->ent;
			return;
		}
	}
}

/*
==============
Actor_UpdatePileUp
==============
*/
void Actor_UpdatePileUp( actor_t *self )
{
	actor_t *other;
	int iTeamMoveWaitTime;

	if ( self->eAnimMode != AI_ANIM_MOVE_CODE )
	{
		Actor_ClearPileUp(self);
		return;
	}

	if ( self->pPileUpActor == self )
	{
		return;
	}

	other = self;

	do
	{
		other = other->pPileUpActor;

		if ( !other )
		{
			Actor_ClearPileUp(self);
			return;
		}
	}
	while ( other->pPileUpActor != other );

	iTeamMoveWaitTime = other->iTeamMoveWaitTime;

	if ( level.time >= other->ent->nextthink )
	{
		iTeamMoveWaitTime += 50;
	}

	if ( level.time < iTeamMoveWaitTime && self->ent != other->pPileUpEnt )
	{
		self->pPileUpActor = other;
		self->pPileUpEnt = other->pPileUpEnt;
	}
	else
	{
		Actor_ClearPileUp(self);
	}
}

/*
==============
Actor_ClearPileUp
==============
*/
void Actor_ClearPileUp( actor_t *self )
{
	self->pPileUpActor = NULL;
	self->pPileUpEnt = NULL;
}

/*
==============
Actor_ClipPathToGoal
==============
*/
void Actor_ClipPathToGoal( actor_t *self )
{
	if ( !Path_ClipToGoal(&self->Path, &self->codeGoal) )
	{
		Actor_ClearPath(self);
	}
}

/*
==============
Actor_BeginTrimPath
==============
*/
void Actor_BeginTrimPath( actor_t *self )
{
	Path_BeginTrim(&self->Path, &self->TrimInfo);
}

/*
==============
Actor_TrimPathToAttack
==============
*/
qboolean Actor_TrimPathToAttack( actor_t *self )
{
	vec3_t vEnemyPos;

	Sentient_GetEyePosition(self->sentient->enemy, vEnemyPos);

	return Path_TrimToSeePoint(&self->Path, &self->TrimInfo, self, self->fMaxSightDistSqrd, self->sentient->enemy->ent->s.number, vEnemyPos);
}

/*
==============
Actor_SetDesiredLookAngles
==============
*/
void __fastcall Actor_SetDesiredLookAngles( ai_orient_t *pOrient, float fPitch, float fYaw )
{
	pOrient->fDesiredLookPitch = AngleNormalize360(fPitch);
	pOrient->fDesiredLookYaw = AngleNormalize360(fYaw);
}

/*
==============
Actor_SetDesiredBodyAngle
==============
*/
void __fastcall Actor_SetDesiredBodyAngle( ai_orient_t *pOrient, float fAngle )
{
	pOrient->fDesiredBodyYaw = AngleNormalize360(fAngle);
}

/*
==============
Actor_SetDesiredAngles
==============
*/
void __fastcall Actor_SetDesiredAngles( ai_orient_t *pOrient, float fPitch, float fYaw )
{
	Actor_SetDesiredLookAngles(pOrient, fPitch, fYaw);
	Actor_SetDesiredBodyAngle(pOrient, fYaw);
}

/*
==============
Actor_SetLookAngles
==============
*/
void __fastcall Actor_SetLookAngles( actor_t *self, float fPitch, float fYaw )
{
	vec3_t vLookAngles;

	self->fLookPitch = AngleNormalize360(fPitch);
	vLookAngles[0] = self->fLookPitch;
	self->fLookYaw = AngleNormalize360(fYaw);
	vLookAngles[1] = self->fLookYaw;
	vLookAngles[2] = 0.0f;
	AngleVectors(vLookAngles, self->vLookForward, self->vLookRight, self->vLookUp);
}

/*
==============
Actor_SetBodyAngle
==============
*/
void __fastcall Actor_SetBodyAngle( actor_t *self, float fAngle )
{
	gentity_t *ent;

	ent = self->ent;
	ent->r.currentAngles[PITCH] = 0.0f;
	ent->r.currentAngles[YAW] = AngleNormalize360(fAngle);
	ent->r.currentAngles[ROLL] = 0.0f;
}

/*
==============
Actor_ChangeAngles
==============
*/
void __fastcall Actor_ChangeAngles( actor_t *self, float fPitch, float fYaw )
{
	Actor_SetDesiredAngles(&self->CodeOrient, fPitch + self->CodeOrient.fDesiredLookPitch, fYaw + self->CodeOrient.fDesiredBodyYaw);
	Actor_SetDesiredAngles(&self->ScriptOrient, fPitch + self->ScriptOrient.fDesiredLookPitch, fYaw + self->ScriptOrient.fDesiredBodyYaw);
	Actor_SetBodyAngle(self, fYaw + self->ent->r.currentAngles[YAW]);
	Actor_SetLookAngles(self, fPitch + self->fLookPitch, fYaw + self->fLookYaw);
}

/*
==============
Actor_UpdateLookAngles
==============
*/
void Actor_UpdateLookAngles( actor_t *self )
{
	ai_orient_t *pOrient;
	float fPitch;
	float fYaw;

	if ( self->ScriptOrient.eMode )
	{
		pOrient = &self->ScriptOrient;
	}
	else
	{
		pOrient = &self->CodeOrient;
	}

	fPitch = AngleSubtract(pOrient->fDesiredLookPitch, self->fLookPitch);

	if ( fPitch > 40.0f )
	{
		fPitch = 40.0f;
	}
	else if ( fPitch < -40.0f )
	{
		fPitch = -40.0f;
	}

	fPitch += self->fLookPitch;

	fYaw = AngleSubtract(pOrient->fDesiredLookYaw, self->fLookYaw);

	if ( fYaw > 40.0f )
	{
		fYaw = 40.0f;
	}
	else if ( fYaw < -40.0f )
	{
		fYaw = -40.0f;
	}

	fYaw += self->fLookYaw;

	Actor_SetLookAngles(self, fPitch, fYaw);
}

/*
==============
Actor_UpdateBodyAngle
==============
*/
void Actor_UpdateBodyAngle( actor_t *self )
{
	float fAngle;
	float fTurnRate;

	if ( self->ScriptOrient.eMode )
	{
		self->fDesiredBodyYaw = self->ScriptOrient.fDesiredBodyYaw;
	}
	else
	{
		self->fDesiredBodyYaw = self->CodeOrient.fDesiredBodyYaw;
	}

	fAngle = AngleSubtract(self->fDesiredBodyYaw, self->ent->r.currentAngles[YAW]);
	fTurnRate = BG_ActorIsProne(&self->ProneInfo, level.time) ? TURN_RATE_PRONE : TURN_RATE;

	if ( fAngle > fTurnRate * 50.0f )
	{
		fAngle = fTurnRate * 50.0f;
	}
	else if ( fAngle < fTurnRate * -50.0f )
	{
		fAngle = fTurnRate * -50.0f;
	}

	Actor_SetBodyAngle(self, fAngle + self->ent->r.currentAngles[YAW]);
}

/*
==============
Actor_ClearMoveHistory
==============
*/
void Actor_ClearMoveHistory( actor_t *self )
{
	int i;

	for ( i = 0; i < 10; i++ )
	{
		Vector2Clear(self->moveHistory[i]);
	}

	self->moveHistoryIndex = 0;
}

/*
==============
Actor_GetMoveHistoryAverage
==============
*/
void Actor_GetMoveHistoryAverage( actor_t *self, float *vDir )
{
	int i;

	VectorClear(vDir);

	for ( i = 0; i < 10; i++ )
	{
		vDir[0] += self->moveHistory[i][0];
		vDir[1] += self->moveHistory[i][1];
	}
}

/*
==============
Actor_UpdateMoveHistory
==============
*/
void Actor_UpdateMoveHistory( actor_t *self )
{
	int i;
	float weight;
	float ratio;
	int index;
	int index2;
	int index3;
	vec2_t vPerp;

	index = self->moveHistoryIndex;
	index2 = ( index ? index : 10 ) - 1;
	index3 = ( index2 ? index2 : 10 ) - 1;
	Vector2Set(vPerp, self->moveHistory[index2][1], -self->moveHistory[index2][0]);

	if ( Dot2Product(vPerp, self->moveHistory[index3]) * Dot2Product(vPerp, self->moveHistory[index]) <= 0.0f )
	{
		if ( Dot2Product(self->moveHistory[index2], self->moveHistory[index]) >= 0.0f
		     && Dot2Product(self->moveHistory[index2], self->moveHistory[index3]) >= 0.0f )
		{
			Vector2Copy(self->moveHistory[index], self->moveHistory[index3]);
		}
	}

	weight = 1.0f;

	for ( i = index + 1; i < 10; i++ )
	{
		ratio = weight;
		weight += 1.0f;
		ratio /= weight;
		self->moveHistory[i][0] *= ratio;
		self->moveHistory[i][1] *= ratio;
	}

	for ( i = 0; i < index; i++ )
	{
		ratio = weight;
		weight += 1.0f;
		ratio /= weight;
		self->moveHistory[i][0] *= ratio;
		self->moveHistory[i][1] *= ratio;
	}

	self->moveHistoryIndex = ( index + 1 ) % 10;
}

/*
==============
Path_UpdateMovementDelta
==============
*/
void __fastcall Path_UpdateMovementDelta( actor_t *self, float fMoveDist )
{
	int index;
	vec2_t vLookDir;
	float t;
	path_t *pPath;
	vec3_t vOrg;
	float dot;
	float sideMove;
	vec3_t vMoveDir;
	vec3_t vEndPos;
	vec3_t vNewDir;
	vec2_t vSideDir;
	float maxSideMove;

	pPath = &self->Path;
	VectorCopy(self->ent->r.currentOrigin, vOrg);
	Path_UpdateLookahead(pPath, vOrg, Actor_IsDodgeEntity(self, self->Physics.iHitEntnum), qfalse);
	VectorCopy(pPath->lookaheadDir, vMoveDir);
	index = self->moveHistoryIndex;
	t = ( fMoveDist * 20.0f - ACTOR_ASSUMED_PATH_SPEED * 0.5f ) / ( ACTOR_ASSUMED_PATH_SPEED * 0.5f );

	if ( t <= 0.0f )
	{
		Vector2Copy(vMoveDir, vLookDir);
	}
	else if ( t >= 1.0f )
	{
		Vector2Copy(self->Path.forwardLookaheadDir2D, vLookDir);
	}
	else
	{
		Vec2Scale(self->Path.forwardLookaheadDir2D, t, vLookDir);
		t = 1.0f - t;
		VectorMA2(vLookDir, t, vMoveDir, vLookDir);
		Vec2Normalize(vLookDir);
	}

	if ( self->sideMove != 0.0f && !Path_CompleteLookahead(pPath) )
	{
		Vector2Set(vSideDir, vMoveDir[1], -vMoveDir[0]);
		Vec2Scale(vMoveDir, pPath->fLookaheadDist, vNewDir);
		sideMove = pPath->fLookaheadDist * 0.5f;
		maxSideMove = I_fabs(self->sideMove);

		if ( sideMove > maxSideMove )
		{
			sideMove = maxSideMove;
		}

		if ( self->sideMove < 0.0f )
		{
			sideMove = -sideMove;
		}

		Vec2Scale(vSideDir, sideMove, vSideDir);
		Vector2Add(vNewDir, vSideDir, vNewDir);
		Vec2Normalize(vNewDir);
		vNewDir[2] = vMoveDir[2];
		VectorMA(vOrg, 60.0f, vNewDir, vEndPos);

		if ( Path_LookaheadPredictionTrace(pPath, vOrg, vEndPos) )
		{
			Vector2Copy(vNewDir, vMoveDir);
			Vector2Copy(vNewDir, vLookDir);
		}
	}

	dot = Dot2Product(pPath->lookaheadDir, pPath->forwardLookaheadDir2D);

	if ( dot < 0.000001f )
	{
		dot = 0.000001f;
	}

	dot = expf(logf(dot) * 0.333f);

	if ( dot < 0.6f )
	{
		dot = 0.6f;
	}

	fMoveDist *= dot;

	if ( fMoveDist > pPath->fLookaheadDist )
	{
		fMoveDist = pPath->fLookaheadDist;
	}

	VectorScale(vMoveDir, fMoveDist, self->Physics.vWishDelta);
	Vector2Copy(vLookDir, self->moveHistory[index]);
	Actor_UpdateMoveHistory(self);
}

/*
==============
Actor_AddStationaryMoveHistory
==============
*/
void Actor_AddStationaryMoveHistory( actor_t *self )
{
	float *hist;

	if ( level.time / 50 % 10 )
	{
		hist = self->moveHistory[self->moveHistoryIndex];
		hist[0] += self->Path.lookaheadDir[0] * 0.1f;
		hist[1] += self->Path.lookaheadDir[1] * 0.1f;
	}
	else
	{
		Actor_UpdateMoveHistory(self);
		hist = self->moveHistory[self->moveHistoryIndex];
		hist[0] = self->Path.lookaheadDir[0] * 0.1f;
		hist[1] = self->Path.lookaheadDir[1] * 0.1f;
	}
}

/*
==============
Actor_IsMoving
==============
*/
bool Actor_IsMoving( actor_t *self )
{
	return self->eAnimMode == AI_ANIM_MOVE_CODE && self->moveMode;
}

/*
==============
Actor_FaceVector
==============
*/
void Actor_FaceVector( ai_orient_t *pOrient, const float *v )
{
	vec3_t vAngle;

	vectoangles(v, vAngle);
	Actor_SetDesiredAngles(pOrient, vAngle[PITCH], vAngle[YAW]);
}

/*
==============
Actor_FaceMotion
==============
*/
static void __fastcall Actor_FaceMotion( actor_t *self, ai_orient_t *pOrient )
{
	vec3_t vDir;
	vec3_t forward;

	if ( !Actor_HasPath(self) || self->eAnimMode != AI_ANIM_MOVE_CODE )
	{
		return;
	}

	if ( self->moveMode && Path_CompleteLookahead(&self->Path) && self->Path.fLookaheadDist < 60.0f
	     && Dot2Product(self->vLookForward, self->Path.lookaheadDir) < 0.0f )
	{
		goto faceCurrent;
	}

	Actor_GetMoveHistoryAverage(self, vDir);

	if ( vDir[0] == 0.0f && vDir[1] == 0.0f )
	{
		goto faceCurrent;
	}

	if ( !self->moveMode )
	{
		Vec2Normalize(vDir);
		YawVectors(pOrient->fDesiredBodyYaw, forward, NULL);

		if ( Dot2Product(forward, vDir) >= 0.9f )
		{
			goto faceCurrent;
		}
	}

	Actor_FaceVector(pOrient, vDir);
	return;

faceCurrent:
	Actor_SetDesiredAngles(pOrient, self->ent->r.currentAngles[PITCH], self->ent->r.currentAngles[YAW]);
}

/*
==============
Actor_GetAnglesToLikelyEnemyPath
==============
*/
static bool __fastcall Actor_GetAnglesToLikelyEnemyPath( actor_t *self, ai_orient_t *pOrient )
{
	team_t eTeam;
	int iTeamFlags;
	float fMinDistSqrd;
	float fDistSqrd;
	sentient_t *pFacingEnemy;
	sentient_t *enemy;
	vec3_t vEnemyPos;
	vec3_t vDelta;
	const pathnode_t *node;

	eTeam = Sentient_EnemyTeam(self->sentient->eTeam);

	if ( eTeam == TEAM_FREE )
	{
		return false;
	}

	if ( self->faceLikelyEnemyPathTime - level.time > 0 )
	{
		return true;
	}

	iTeamFlags = 1 << eTeam;
	fMinDistSqrd = FLT_MAX;
	pFacingEnemy = NULL;

	for ( enemy = Sentient_FirstSentient(iTeamFlags); enemy; enemy = Sentient_NextSentient(enemy, iTeamFlags) )
	{
		Sentient_GetOrigin(enemy, vEnemyPos);
		VectorSubtract(vEnemyPos, self->ent->r.currentOrigin, vDelta);
		fDistSqrd = Vec3LengthSq(vDelta);

		if ( enemy->ent->client )
		{
			fDistSqrd *= 0.25f;
		}

		if ( fMinDistSqrd > fDistSqrd )
		{
			fMinDistSqrd = fDistSqrd;
			pFacingEnemy = enemy;
		}
	}

	if ( !pFacingEnemy )
	{
		return false;
	}

	self->faceLikelyEnemyPathTime = level.time + 3000;
	node = Path_FindFacingNode(self->sentient, pFacingEnemy, NULL);

	if ( !node )
	{
		return false;
	}

	VectorSubtract(node->constant.vOrigin, self->ent->r.currentOrigin, vDelta);

	if ( Dot2Product(vDelta, vDelta) >= 1.0f )
	{
		Actor_FaceVector(pOrient, vDelta);
	}

	return true;
}

/*
==============
Actor_FaceLikelyEnemyPath
==============
*/
void Actor_FaceLikelyEnemyPath( actor_t *self, ai_orient_t *pOrient )
{
	pathnode_t *node;

	if ( Actor_GetAnglesToLikelyEnemyPath(self, pOrient) )
	{
		return;
	}

	node = self->sentient->pClaimedNode;

	if ( node && Path_IsValidClaimNode(node) && Actor_PointNearNode(self->ent->r.currentOrigin, node) )
	{
		Actor_SetDesiredAngles(pOrient, 0.0f, node->constant.fAngle);
	}
}

static const float FACE_NODE_PATH_TIME = 300.0f;

/*
==============
Actor_FaceEnemy
==============
*/
void Actor_FaceEnemy( actor_t *self, ai_orient_t *pOrient )
{
	vec3_t v;
	sentient_info_t *pInfo;
	const pathnode_t *node;

	if ( !self->sentient->enemy )
	{
		Actor_FaceLikelyEnemyPath(self, pOrient);
		return;
	}

	pInfo = &self->sentientInfo[self->sentient->enemy - level.sentients];

	if ( !pInfo->VisCache.bVisible )
	{
		if ( !pInfo->VisCache.iLastVisTime )
		{
			Actor_FaceLikelyEnemyPath(self, pOrient);
			return;
		}

		if ( !Actor_HasPath(self) )
		{
			if ( level.time - pInfo->VisCache.iLastVisTime >= 5000 )
			{
				Actor_FaceLikelyEnemyPath(self, pOrient);
			}

			return;
		}

		if ( self->Path.iPathTime + FACE_NODE_PATH_TIME < level.time && level.time - pInfo->VisCache.iLastVisTime > 500 )
		{
			node = Path_FindFacingNode(self->sentient, self->sentient->enemy, pInfo);

			if ( node )
			{
				VectorSubtract(node->constant.vOrigin, self->ent->r.currentOrigin, v);

				if ( Dot2Product(v, v) >= 1.0f )
				{
					Actor_FaceVector(pOrient, v);
				}

				return;
			}
		}
	}

	Sentient_GetOrigin(self->sentient->enemy, v);
	VectorSubtract(v, self->ent->r.currentOrigin, v);

	if ( v[1] * v[1] + v[0] * v[0] >= 1.0f )
	{
		Actor_FaceVector(pOrient, v);
	}
}

/*
==============
Actor_FaceGoodShootPos
==============
*/
bool Actor_FaceGoodShootPos( actor_t *self, ai_orient_t *pOrient )
{
	vec3_t vDir;

	if ( !self->goodShootPosValid )
	{
		return false;
	}

	VectorSubtract(self->goodShootPos, self->ent->r.currentOrigin, vDir);
	Vec3Normalize(vDir);

	if ( Path_MayFaceEnemy(&self->Path, vDir, self->ent->r.currentOrigin) )
	{
		Actor_FaceVector(pOrient, vDir);
		return true;
	}

	return false;
}

/*
==============
Actor_FaceEnemyOrMotion
==============
*/
static void __fastcall Actor_FaceEnemyOrMotion( actor_t *self, ai_orient_t *pOrient )
{
	vec3_t vEnemyPos;
	vec3_t vEnemyDir;
	float enemyDistSqrd;

	if ( !Actor_HasPath(self) || ( self->Physics.vVelocity[0] == 0.0f && self->Physics.vVelocity[1] == 0.0f ) )
	{
		Actor_FaceEnemy(self, pOrient);
		return;
	}

	if ( !self->sentient->enemy || !Actor_CanSeeEnemy(self) )
	{
		Actor_FaceMotion(self, pOrient);
		return;
	}

	self->faceEnemyEndTime = level.time + 500;
	Sentient_GetOrigin(self->sentient->enemy, vEnemyPos);
	enemyDistSqrd = Vec3DistanceSq(self->ent->r.currentOrigin, vEnemyPos);

	if ( enemyDistSqrd > FACE_ENEMY_DIST_SQRD )
	{
		Actor_FaceMotion(self, pOrient);
		return;
	}

	VectorSubtract(vEnemyPos, self->ent->r.currentOrigin, vEnemyDir);
	Vec3Normalize(vEnemyDir);

	if ( !Path_MayFaceEnemy(&self->Path, vEnemyDir, self->ent->r.currentOrigin) )
	{
		Actor_FaceMotion(self, pOrient);
		return;
	}

	Actor_FaceEnemy(self, pOrient);
}

/*
==============
Actor_FaceEnemyOrMotionSidestep
==============
*/
static void __fastcall Actor_FaceEnemyOrMotionSidestep( actor_t *self, ai_orient_t *pOrient )
{
	vec3_t vEnemyPos;
	vec3_t vEnemyDir;

	if ( Actor_HasPath(self) && ( self->Physics.vVelocity[0] != 0.0f || self->Physics.vVelocity[1] != 0.0f ) )
	{
		Sentient_GetOrigin(self->sentient->enemy, vEnemyPos);
		VectorSubtract(vEnemyPos, self->ent->r.currentOrigin, vEnemyDir);
		Vec3Normalize(vEnemyDir);

		if ( Path_MayFaceEnemy(&self->Path, vEnemyDir, self->ent->r.currentOrigin) )
		{
			Actor_FaceEnemy(self, pOrient);
		}
		else
		{
			Actor_FaceMotion(self, pOrient);
		}
		return;
	}

	Actor_FaceEnemy(self, pOrient);
}

/*
==============
Actor_DecideOrientation
==============
*/
void Actor_DecideOrientation( actor_t *self )
{
	ai_orient_t *pOrient;
	pathnode_t *node;

	if ( self->ScriptOrient.eMode )
	{
		pOrient = &self->ScriptOrient;
	}
	else
	{
		pOrient = &self->CodeOrient;
	}

	switch ( pOrient->eMode )
	{
	case AI_ORIENT_DONT_CHANGE:
		break;

	case AI_ORIENT_TO_MOTION:
		Actor_FaceMotion(self, pOrient);
		break;

	case AI_ORIENT_TO_ENEMY:
		Actor_FaceEnemy(self, pOrient);
		break;

	case AI_ORIENT_TO_ENEMY_OR_MOTION:
		Actor_FaceEnemyOrMotion(self, pOrient);
		break;

	case AI_ORIENT_TO_ENEMY_OR_MOTION_SIDESTEP:
		Actor_FaceEnemyOrMotionSidestep(self, pOrient);
		break;

	case AI_ORIENT_TO_GOAL:
		node = self->sentient->pClaimedNode;

		if ( node && Path_IsValidClaimNode(node) )
		{
			Actor_SetDesiredAngles(pOrient, 0.0f, node->constant.fAngle);
		}
		break;
	}
}

/*
==============
Actor_SetOrientMode
==============
*/
void Actor_SetOrientMode( actor_t *self, ai_orient_mode_t eMode )
{
	self->CodeOrient.eMode = eMode;
}

/*
==============
G_GetActorFriendlyIndex
==============
*/
int G_GetActorFriendlyIndex( int iEntNum )
{
	gentity_t *ent;

	if ( !level.bDrawCompassFriendlies )
	{
		return -1;
	}

	ent = &g_entities[iEntNum];

	if ( !ent->actor || !ent->actor->bDrawOnCompass || ent->sentient->eTeam != TEAM_ALLIES )
	{
		return -1;
	}

	return ent->actor - level.actors;
}

/*
==============
G_GetClientActorIndexAndTeam
==============
*/
void G_GetClientActorIndexAndTeam( int iEntNum, int *actorIndex, int *team )
{
	*actorIndex = level.specialIndex[iEntNum];
	*team = level.actorTeam[*actorIndex];
}

/*
==============
G_GetClientActorFriendlyIndex
==============
*/
int G_GetClientActorFriendlyIndex( int iEntNum )
{
	unsigned int actorIndex;

	actorIndex = level.specialIndex[iEntNum];

	return level.actorOnCompass[actorIndex] ? actorIndex : -1;
}

/*
==============
G_GetClientActorTeam
==============
*/
int G_GetClientActorTeam( int iEntNum )
{
	return level.actorTeam[level.specialIndex[iEntNum]];
}

/*
==============
G_GetFriendlyIndexActor
==============
*/
gentity_t *G_GetFriendlyIndexActor( int iIndex )
{
	return level.actors[iIndex].ent;
}

/*
==============
Actor_UpdateDesiredChainPos
==============
*/
void Actor_UpdateDesiredChainPos( actor_t *self )
{
	pathnode_t *node;
	sentient_t *sentient;
	sentient_t *pGoalSentient;

	sentient = self->sentient;

	if ( self->scriptGoalEnt )
	{
		pGoalSentient = self->scriptGoalEnt->sentient;

		if ( pGoalSentient )
		{
			if ( pGoalSentient->eTeam != Sentient_EnemyTeam(sentient->eTeam) )
			{
				if ( self->iFollowMin <= self->iFollowMax )
				{
					Actor_UpdateDesiredChainPosInternal(self, pGoalSentient, self->iFollowMin, self->iFollowMax);
					node = self->pDesiredChainPos;

					if ( node && !sentient->pClaimedNode && Path_CanClaimNode(node, sentient) )
					{
						Sentient_ClaimNode(sentient, node);
					}

					return;
				}
			}
			else
			{
				Actor_GetPerfectInfo(self, pGoalSentient);
			}
		}
	}

	self->pDesiredChainPos = NULL;
}

/*
==============
Actor_UpdateGoalPos
==============
*/
void Actor_UpdateGoalPos( actor_t *self )
{
	pathnode_t *node;
	sentient_t *pGoalSentient;
	float updatedGoalHeight;

	if ( self->useEnemyGoal )
	{
		VectorCopy(self->sentientInfo[self->sentient->enemy - level.sentients].vLastKnownPos, self->codeGoal.pos);
		self->codeGoalSrc = AI_GOAL_SRC_ENEMY;
		self->codeGoal.volume = NULL;
		Actor_SetGoalRadius(&self->codeGoal, self->pathEnemyFightDist);
		if ( self->pathEnemyFightDist > 80.0f )
		{
			updatedGoalHeight = 512.0f;
		}
		else
		{
			updatedGoalHeight = 80.0f;
		}
		Actor_SetGoalHeight(&self->codeGoal, updatedGoalHeight);
		return;
	}

	if ( self->scriptGoalEnt )
	{
		self->codeGoal.volume = NULL;
		pGoalSentient = self->scriptGoalEnt->sentient;

		if ( pGoalSentient && pGoalSentient->eTeam != Sentient_EnemyTeam(self->sentient->eTeam) && self->iFollowMin <= self->iFollowMax )
		{
			self->codeGoalSrc = AI_GOAL_SRC_FRIENDLY_CHAIN;
			node = self->pDesiredChainPos;

			if ( !node )
			{
				VectorCopy(self->ent->r.currentOrigin, self->codeGoal.pos);
			}
			else
			{
				VectorCopy(node->constant.vOrigin, self->codeGoal.pos);

				if ( node->constant.fRadius != 0.0f )
				{
					Actor_SetGoalRadius(&self->codeGoal, node->constant.fRadius);
					Actor_SetGoalHeight(&self->codeGoal, self->scriptGoal.height);
				}
			}

			return;
		}

		VectorCopy(self->scriptGoalEnt->r.currentOrigin, self->codeGoal.pos);
		self->codeGoalSrc = AI_GOAL_SRC_SCRIPT_ENTITY_GOAL;
	}
	else
	{
		VectorCopy(self->scriptGoal.pos, self->codeGoal.pos);
		self->codeGoalSrc = AI_GOAL_SRC_SCRIPT_GOAL;
		self->codeGoal.volume = self->scriptGoal.volume;
	}

	Actor_SetGoalRadius(&self->codeGoal, self->scriptGoal.radius);
	Actor_SetGoalHeight(&self->codeGoal, self->scriptGoal.height);
}

/*
==============
Actor_SetGoalRadius
==============
*/
void __fastcall Actor_SetGoalRadius( actor_goal_t *goal, float radius )
{
	if ( radius < 4.0f )
	{
		radius = 4.0f;
	}
	goal->radius = radius;
}

/*
==============
Actor_SetGoalHeight
==============
*/
void __fastcall Actor_SetGoalHeight( actor_goal_t *goal, float height )
{
	if ( height < 80.0f )
	{
		height = 80.0f;
	}
	goal->height = height;
}

/*
==============
Actor_UpdateDesiredChainPosInternal
==============
*/
static void __fastcall Actor_UpdateDesiredChainPosInternal( actor_t *self, sentient_t *pGoalSentient, int iFollowMin, int iFollowMax )
{
	pathnode_t *pRefPos;
	sentient_t *sentient;
	int iDepth;
	vec3_t vOrg;

	sentient = self->sentient;

	if ( self->pDesiredChainPos && !sentient->pClaimedNode && !Path_CanClaimNode(self->pDesiredChainPos, sentient) )
	{
		self->pDesiredChainPos = NULL;
	}

	Sentient_UpdateActualChainPos(pGoalSentient);
	pRefPos = pGoalSentient->pActualChainPos;

	if ( !pRefPos )
	{
		Com_Error(ERR_DROP, "\x15Sentient %s at (%.0f %.0f %.0f) is following the sentient %s at (%.0f %.0f %.0f) that is not on a friendly chain",
			SL_ConvertToString(self->ent->classname),
			self->ent->r.currentOrigin[0], self->ent->r.currentOrigin[1], self->ent->r.currentOrigin[2],
			SL_ConvertToString(pGoalSentient->ent->classname),
			pGoalSentient->ent->r.currentOrigin[0], pGoalSentient->ent->r.currentOrigin[1], pGoalSentient->ent->r.currentOrigin[2]);
	}

	if ( self->pDesiredChainPos && self->pDesiredChainPos->constant.wChainId == pRefPos->constant.wChainId )
	{
		iDepth = self->pDesiredChainPos->constant.wChainDepth - pRefPos->constant.wChainDepth;

		if ( iDepth >= iFollowMin && iDepth <= iFollowMax )
		{
			Sentient_GetOrigin(sentient, vOrg);

			if ( Vec3DistanceSq(self->pDesiredChainPos->constant.vOrigin, vOrg) <= DESIRED_CHAIN_POS_DIST_SQRD )
			{
				return;
			}
		}
	}

	self->pDesiredChainPos = Path_ChooseChainPos(pRefPos, iFollowMin, iFollowMax, self, self->chainFallback);
}

/*
==============
Actor_ClearScriptOrient
==============
*/
void Actor_ClearScriptOrient( actor_t *self )
{
	if ( !self->ScriptOrient.eMode )
	{
		self->ScriptOrient = self->CodeOrient;
	}
	else
	{
		self->CodeOrient = self->ScriptOrient;
	}

	self->ScriptOrient.eMode = AI_ORIENT_INVALID;
}

/*
==============
Actor_IsInsideArc
==============
*/
bool __fastcall Actor_IsInsideArc( actor_t *self, const float *origin, float radius, float angle0, float angle1, float halfHeight )
{
	return IsPosInsideArc(self->ent->r.currentOrigin, 15.0f, origin, radius, angle0, angle1, halfHeight);
}

/*
==============
Actor_SetSubState
==============
*/
void Actor_SetSubState( actor_t *self, ai_substate_t eSubState )
{
	self->eSubState = eSubState;
}
